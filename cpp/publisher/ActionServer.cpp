#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>
#include <fastdds/dds/domain/DomainParticipantFactory.hpp>
#include <fastdds/dds/domain/DomainParticipant.hpp>
#include <fastdds/dds/topic/TypeSupport.hpp>
#include <fastdds/dds/subscriber/Subscriber.hpp>
#include <fastdds/dds/subscriber/DataReader.hpp>
#include <fastdds/dds/subscriber/DataReaderListener.hpp>
#include <fastdds/dds/publisher/Publisher.hpp>
#include <fastdds/dds/publisher/DataWriter.hpp>
#include "RobotAction.h"

using namespace eprosima::fastdds::dds;

class RobotActionListener : public DataReaderListener
{
private:
    DataWriter* feedback_writer_;
    DataWriter* result_writer_;
    RobotGoal current_goal_;
    bool goal_active_;

public:
    RobotActionListener(DataWriter* feedback_writer, DataWriter* result_writer)
        : feedback_writer_(feedback_writer)
        , result_writer_(result_writer)
        , goal_active_(false)
    {
    }

    void on_data_available(DataReader* reader) override
    {
        SampleInfo info;
        RobotGoal goal;

        if (reader->take_next_sample(&goal, &info) == ReturnCode_t::RETCODE_OK)
        {
            if (info.valid_data && !goal_active_)
            {
                goal_active_ = true;
                current_goal_ = goal;
                std::cout << "Received goal: target_x=" << goal.target_x() 
                          << ", target_y=" << goal.target_y() 
                          << ", target_theta=" << goal.target_theta() << std::endl;

                // Simulate robot movement
                execute_action();
            }
        }
    }

private:
    void execute_action()
    {
        RobotFeedback feedback;
        RobotResult result;
        
        double current_x = 0.0;
        double current_y = 0.0;
        double current_theta = 0.0;
        
        double dx = current_goal_.target_x() - current_x;
        double dy = current_goal_.target_y() - current_y;
        double distance = std::sqrt(dx * dx + dy * dy);
        double target_theta = std::atan2(dy, dx);
        
        const int steps = 10;
        const double step_size = distance / steps;
        
        for (int i = 0; i <= steps; ++i)
        {
            double progress = (double)i / steps;
            current_x = current_goal_.target_x() * progress;
            current_y = current_goal_.target_y() * progress;
            current_theta = current_goal_.target_theta() * progress;
            
            // Send feedback
            feedback.current_x(current_x);
            feedback.current_y(current_y);
            feedback.current_theta(current_theta);
            feedback.progress_percent(progress * 100.0);
            feedback_writer_->write(&feedback);
            
            std::cout << "Feedback: x=" << current_x << ", y=" << current_y 
                      << ", progress=" << feedback.progress_percent() << "%" << std::endl;
            
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        
        // Send result
        result.success(true);
        result.final_x(current_goal_.target_x());
        result.final_y(current_goal_.target_y());
        result.final_theta(current_goal_.target_theta());
        result.message("Action completed successfully");
        result_writer_->write(&result);
        
        std::cout << "Result: success=true, final_x=" << result.final_x() 
                  << ", final_y=" << result.final_y() << std::endl;
        
        goal_active_ = false;
    }
};

class RobotActionServer
{
private:
    DomainParticipant* participant_;
    Subscriber* subscriber_;
    Publisher* publisher_;
    Topic* goal_topic_;
    Topic* feedback_topic_;
    Topic* result_topic_;
    DataReader* goal_reader_;
    DataWriter* feedback_writer_;
    DataWriter* result_writer_;
    TypeSupport goal_type_;
    TypeSupport feedback_type_;
    TypeSupport result_type_;
    RobotActionListener* listener_;

public:
    RobotActionServer()
        : participant_(nullptr)
        , subscriber_(nullptr)
        , publisher_(nullptr)
        , goal_topic_(nullptr)
        , feedback_topic_(nullptr)
        , result_topic_(nullptr)
        , goal_reader_(nullptr)
        , feedback_writer_(nullptr)
        , result_writer_(nullptr)
        , goal_type_(new RobotGoalPubSubType())
        , feedback_type_(new RobotFeedbackPubSubType())
        , result_type_(new RobotResultPubSubType())
        , listener_(nullptr)
    {
    }

    ~RobotActionServer()
    {
        if (goal_reader_ != nullptr)
        {
            subscriber_->delete_datareader(goal_reader_);
        }
        if (feedback_writer_ != nullptr)
        {
            publisher_->delete_datawriter(feedback_writer_);
        }
        if (result_writer_ != nullptr)
        {
            publisher_->delete_datawriter(result_writer_);
        }
        if (subscriber_ != nullptr)
        {
            participant_->delete_subscriber(subscriber_);
        }
        if (publisher_ != nullptr)
        {
            participant_->delete_publisher(publisher_);
        }
        if (goal_topic_ != nullptr)
        {
            participant_->delete_topic(goal_topic_);
        }
        if (feedback_topic_ != nullptr)
        {
            participant_->delete_topic(feedback_topic_);
        }
        if (result_topic_ != nullptr)
        {
            participant_->delete_topic(result_topic_);
        }
        if (listener_ != nullptr)
        {
            delete listener_;
        }
        DomainParticipantFactory::get_instance()->delete_participant(participant_);
    }

    bool init()
    {
        // Create DomainParticipant
        DomainParticipantQos participantQos;
        participantQos.name("RobotActionServer");
        participant_ = DomainParticipantFactory::get_instance()->create_participant(0, participantQos);

        if (participant_ == nullptr)
        {
            return false;
        }

        // Register Types
        goal_type_.register_type(participant_);
        feedback_type_.register_type(participant_);
        result_type_.register_type(participant_);

        // Create Subscriber
        subscriber_ = participant_->create_subscriber(SUBSCRIBER_QOS_DEFAULT, nullptr);
        if (subscriber_ == nullptr)
        {
            return false;
        }

        // Create Publisher
        publisher_ = participant_->create_publisher(PUBLISHER_QOS_DEFAULT, nullptr);
        if (publisher_ == nullptr)
        {
            return false;
        }

        // Create Topics
        goal_topic_ = participant_->create_topic("RobotActionGoal", 
                                                "RobotGoal", TOPIC_QOS_DEFAULT);
        feedback_topic_ = participant_->create_topic("RobotActionFeedback", 
                                                     "RobotFeedback", TOPIC_QOS_DEFAULT);
        result_topic_ = participant_->create_topic("RobotActionResult", 
                                                   "RobotResult", TOPIC_QOS_DEFAULT);

        if (goal_topic_ == nullptr || feedback_topic_ == nullptr || result_topic_ == nullptr)
        {
            return false;
        }

        // Create DataWriters
        feedback_writer_ = publisher_->create_datawriter(feedback_topic_, 
                                                         DATAWRITER_QOS_DEFAULT, nullptr);
        result_writer_ = publisher_->create_datawriter(result_topic_, 
                                                       DATAWRITER_QOS_DEFAULT, nullptr);

        if (feedback_writer_ == nullptr || result_writer_ == nullptr)
        {
            return false;
        }

        // Create DataReader
        listener_ = new RobotActionListener(feedback_writer_, result_writer_);
        goal_reader_ = subscriber_->create_datareader(goal_topic_, 
                                                      DATAREADER_QOS_DEFAULT, listener_);
        if (goal_reader_ == nullptr)
        {
            return false;
        }

        std::cout << "Robot Action Server created, waiting for goals..." << std::endl;
        return true;
    }

    void run()
    {
        std::cout << "Action server running. Press Enter to stop..." << std::endl;
        std::cin.get();
    }
};

int main(int argc, char** argv)
{
    std::cout << "Starting Robot Action Server..." << std::endl;

    RobotActionServer* server = new RobotActionServer();
    if (server->init())
    {
        server->run();
    }

    delete server;
    return 0;
}
