#include <iostream>
#include <thread>
#include <fastdds/dds/domain/DomainParticipantFactory.hpp>
#include <fastdds/dds/domain/DomainParticipant.hpp>
#include <fastdds/dds/topic/TypeSupport.hpp>
#include <fastdds/dds/subscriber/Subscriber.hpp>
#include <fastdds/dds/subscriber/DataReader.hpp>
#include <fastdds/dds/subscriber/DataReaderListener.hpp>
#include <fastdds/dds/publisher/Publisher.hpp>
#include <fastdds/dds/publisher/DataWriter.hpp>
#include "CalculatorService.h"

using namespace eprosima::fastdds::dds;

class CalculatorServiceListener : public DataReaderListener
{
private:
    DataWriter* response_writer_;
    CalculatorResponse response_;

public:
    CalculatorServiceListener(DataWriter* writer)
        : response_writer_(writer)
    {
    }

    void on_data_available(DataReader* reader) override
    {
        SampleInfo info;
        CalculatorRequest request;

        if (reader->take_next_sample(&request, &info) == ReturnCode_t::RETCODE_OK)
        {
            if (info.valid_data)
            {
                std::cout << "Received request: " << request.operand1() 
                          << " " << operation_to_string(request.operation()) 
                          << " " << request.operand2() << std::endl;

                // Calculate result
                double result = 0.0;
                bool success = true;
                std::string error_msg = "";

                switch (request.operation())
                {
                    case Operation::ADD:
                        result = request.operand1() + request.operand2();
                        break;
                    case Operation::SUBTRACT:
                        result = request.operand1() - request.operand2();
                        break;
                    case Operation::MULTIPLY:
                        result = request.operand1() * request.operand2();
                        break;
                    case Operation::DIVIDE:
                        if (request.operand2() != 0.0)
                        {
                            result = request.operand1() / request.operand2();
                        }
                        else
                        {
                            success = false;
                            error_msg = "Division by zero";
                        }
                        break;
                }

                // Send response
                response_.result(result);
                response_.success(success);
                response_.error_message(error_msg);
                response_writer_->write(&response_);

                std::cout << "Sent response: result=" << result 
                          << ", success=" << (success ? "true" : "false") << std::endl;
            }
        }
    }

private:
    std::string operation_to_string(Operation op)
    {
        switch (op)
        {
            case Operation::ADD: return "+";
            case Operation::SUBTRACT: return "-";
            case Operation::MULTIPLY: return "*";
            case Operation::DIVIDE: return "/";
            default: return "?";
        }
    }
};

class CalculatorServiceServer
{
private:
    DomainParticipant* participant_;
    Subscriber* subscriber_;
    Publisher* publisher_;
    Topic* request_topic_;
    Topic* response_topic_;
    DataReader* request_reader_;
    DataWriter* response_writer_;
    TypeSupport request_type_;
    TypeSupport response_type_;
    CalculatorServiceListener* listener_;

public:
    CalculatorServiceServer()
        : participant_(nullptr)
        , subscriber_(nullptr)
        , publisher_(nullptr)
        , request_topic_(nullptr)
        , response_topic_(nullptr)
        , request_reader_(nullptr)
        , response_writer_(nullptr)
        , request_type_(new CalculatorRequestPubSubType())
        , response_type_(new CalculatorResponsePubSubType())
        , listener_(nullptr)
    {
    }

    ~CalculatorServiceServer()
    {
        if (request_reader_ != nullptr)
        {
            subscriber_->delete_datareader(request_reader_);
        }
        if (response_writer_ != nullptr)
        {
            publisher_->delete_datawriter(response_writer_);
        }
        if (subscriber_ != nullptr)
        {
            participant_->delete_subscriber(subscriber_);
        }
        if (publisher_ != nullptr)
        {
            participant_->delete_publisher(publisher_);
        }
        if (request_topic_ != nullptr)
        {
            participant_->delete_topic(request_topic_);
        }
        if (response_topic_ != nullptr)
        {
            participant_->delete_topic(response_topic_);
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
        participantQos.name("CalculatorServiceServer");
        participant_ = DomainParticipantFactory::get_instance()->create_participant(0, participantQos);

        if (participant_ == nullptr)
        {
            return false;
        }

        // Register Types
        request_type_.register_type(participant_);
        response_type_.register_type(participant_);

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
        request_topic_ = participant_->create_topic("CalculatorServiceRequest", 
                                                     "CalculatorRequest", TOPIC_QOS_DEFAULT);
        response_topic_ = participant_->create_topic("CalculatorServiceResponse", 
                                                     "CalculatorResponse", TOPIC_QOS_DEFAULT);

        if (request_topic_ == nullptr || response_topic_ == nullptr)
        {
            return false;
        }

        // Create DataWriter first (needed by listener)
        response_writer_ = publisher_->create_datawriter(response_topic_, 
                                                         DATAWRITER_QOS_DEFAULT, nullptr);
        if (response_writer_ == nullptr)
        {
            return false;
        }

        // Create DataReader with listener
        listener_ = new CalculatorServiceListener(response_writer_);
        request_reader_ = subscriber_->create_datareader(request_topic_, 
                                                         DATAREADER_QOS_DEFAULT, listener_);
        if (request_reader_ == nullptr)
        {
            return false;
        }

        std::cout << "Calculator Service Server created, waiting for requests..." << std::endl;
        return true;
    }

    void run()
    {
        std::cout << "Service server running. Press Enter to stop..." << std::endl;
        std::cin.get();
    }
};

int main(int argc, char** argv)
{
    std::cout << "Starting Calculator Service Server..." << std::endl;

    CalculatorServiceServer* server = new CalculatorServiceServer();
    if (server->init())
    {
        server->run();
    }

    delete server;
    return 0;
}
