#!/usr/bin/env python3

import sys
import time
import signal
import fastdds
import HelloWorld

DESCRIPTION = """HelloWorld Subscriber example for Fast DDS python bindings"""
USAGE = ('python3 topic_subscriber.py')

# To capture ctrl+C
def signal_handler(sig, frame):
    print('Interrupted!')
    sys.exit(0)

class ReaderListener(fastdds.DataReaderListener):
    def __init__(self):
        super().__init__()
        self.samples_received = 0

    def on_subscription_matched(self, datareader, info):
        if (0 < info.current_count_change):
            print("Subscriber matched publisher {}".format(info.last_publication_handle))
        else:
            print("Subscriber unmatched publisher {}".format(info.last_publication_handle))

    def on_data_available(self, reader):
        info = fastdds.SampleInfo()
        data = HelloWorld.HelloWorld()
        reader.take_next_sample(data, info)
        
        if info.valid_data:
            print("Received: id={}, message=\"{}\", timestamp={}".format(
                data.id(), data.message(), data.timestamp()))
            self.samples_received += 1

class HelloWorldSubscriber:
    def __init__(self):
        factory = fastdds.DomainParticipantFactory.get_instance()
        self.participant_qos = fastdds.DomainParticipantQos()
        factory.get_default_participant_qos(self.participant_qos)
        self.participant_qos.name("HelloWorldSubscriber")
        self.participant = factory.create_participant(0, self.participant_qos)

        self.topic_data_type = HelloWorld.HelloWorldPubSubType()
        self.topic_data_type.setName("HelloWorld")
        self.type_support = fastdds.TypeSupport(self.topic_data_type)
        self.participant.register_type(self.type_support)

        self.topic_qos = fastdds.TopicQos()
        self.participant.get_default_topic_qos(self.topic_qos)
        self.topic = self.participant.create_topic(
            "HelloWorldTopic", self.topic_data_type.getName(), self.topic_qos)

        self.subscriber_qos = fastdds.SubscriberQos()
        self.participant.get_default_subscriber_qos(self.subscriber_qos)
        self.subscriber = self.participant.create_subscriber(self.subscriber_qos)

        self.listener = ReaderListener()
        self.reader_qos = fastdds.DataReaderQos()
        self.subscriber.get_default_datareader_qos(self.reader_qos)
        self.reader = self.subscriber.create_datareader(
            self.topic, self.reader_qos, self.listener)

    def delete(self):
        factory = fastdds.DomainParticipantFactory.get_instance()
        self.participant.delete_contained_entities()
        factory.delete_participant(self.participant)

    def run(self, samples):
        print("HelloWorld Subscriber created, waiting for data...")
        print("Press Ctrl+C to stop")
        
        signal.signal(signal.SIGINT, signal_handler)
        
        while self.listener.samples_received < samples:
            time.sleep(0.1)
        
        print(f"Received {self.listener.samples_received} samples")
        self.delete()

def main():
    print("Starting HelloWorld Subscriber...")
    
    subscriber = HelloWorldSubscriber()
    subscriber.run(10)
    
    print("Subscriber finished")

if __name__ == "__main__":
    main()
