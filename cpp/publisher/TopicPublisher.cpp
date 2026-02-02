#include <iostream>
#include <chrono>
#include <thread>
#include <fastdds/dds/domain/DomainParticipantFactory.hpp>
#include <fastdds/dds/domain/DomainParticipant.hpp>
#include <fastdds/dds/topic/TypeSupport.hpp>
#include <fastdds/dds/publisher/Publisher.hpp>
#include <fastdds/dds/publisher/DataWriter.hpp>
#include <fastdds/dds/publisher/DataWriterListener.hpp>
#include "HelloWorld.h"

using namespace eprosima::fastdds::dds;

class HelloWorldPublisher
{
private:
    DomainParticipant* participant_;
    Publisher* publisher_;
    Topic* topic_;
    DataWriter* writer_;
    TypeSupport type_;
    HelloWorld hello_;

public:
    HelloWorldPublisher()
        : participant_(nullptr)
        , publisher_(nullptr)
        , topic_(nullptr)
        , writer_(nullptr)
        , type_(new HelloWorldPubSubType())
    {
    }

    ~HelloWorldPublisher()
    {
        if (writer_ != nullptr)
        {
            publisher_->delete_datawriter(writer_);
        }
        if (publisher_ != nullptr)
        {
            participant_->delete_publisher(publisher_);
        }
        if (topic_ != nullptr)
        {
            participant_->delete_topic(topic_);
        }
        DomainParticipantFactory::get_instance()->delete_participant(participant_);
    }

    bool init()
    {
        // Create DomainParticipant
        DomainParticipantQos participantQos;
        participantQos.name("HelloWorldPublisher");
        participant_ = DomainParticipantFactory::get_instance()->create_participant(0, participantQos);

        if (participant_ == nullptr)
        {
            return false;
        }

        // Register Type
        type_.register_type(participant_);

        // Create Publisher
        publisher_ = participant_->create_publisher(PUBLISHER_QOS_DEFAULT, nullptr);
        if (publisher_ == nullptr)
        {
            return false;
        }

        // Create Topic
        topic_ = participant_->create_topic("HelloWorldTopic", "HelloWorld", TOPIC_QOS_DEFAULT);
        if (topic_ == nullptr)
        {
            return false;
        }

        // Create DataWriter
        writer_ = publisher_->create_datawriter(topic_, DATAWRITER_QOS_DEFAULT, nullptr);
        if (writer_ == nullptr)
        {
            return false;
        }

        std::cout << "HelloWorld Publisher created, waiting for Subscribers..." << std::endl;
        return true;
    }

    bool publish()
    {
        if (writer_ != nullptr)
        {
            auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            
            hello_.id(hello_.id() + 1);
            hello_.message("Hello from C++ Publisher!");
            hello_.timestamp(now);

            writer_->write(&hello_);
            std::cout << "Published: id=" << hello_.id() 
                      << ", message=\"" << hello_.message() 
                      << "\", timestamp=" << hello_.timestamp() << std::endl;
            return true;
        }
        return false;
    }

    void run(uint32_t samples)
    {
        uint32_t samples_sent = 0;
        while (samples_sent < samples)
        {
            if (publish())
            {
                samples_sent++;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
    }
};

int main(int argc, char** argv)
{
    std::cout << "Starting HelloWorld Publisher..." << std::endl;

    HelloWorldPublisher* mypub = new HelloWorldPublisher();
    if (mypub->init())
    {
        mypub->run(10);
    }

    delete mypub;
    return 0;
}
