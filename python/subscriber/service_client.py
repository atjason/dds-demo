#!/usr/bin/env python3

import sys
import time
import fastdds
import CalculatorService

DESCRIPTION = """Calculator Service Client example for Fast DDS python bindings"""
USAGE = ('python3 service_client.py')

class ResponseListener(fastdds.DataReaderListener):
    def __init__(self):
        super().__init__()
        self.response_received = False
        self.response_data = None

    def on_subscription_matched(self, datareader, info):
        if (0 < info.current_count_change):
            print("Response reader matched")
        else:
            print("Response reader unmatched")

    def on_data_available(self, reader):
        info = fastdds.SampleInfo()
        data = CalculatorService.CalculatorResponse()
        reader.take_next_sample(data, info)
        
        if info.valid_data:
            self.response_data = data
            self.response_received = True

class CalculatorServiceClient:
    def __init__(self):
        factory = fastdds.DomainParticipantFactory.get_instance()
        self.participant_qos = fastdds.DomainParticipantQos()
        factory.get_default_participant_qos(self.participant_qos)
        self.participant_qos.name("CalculatorServiceClient")
        self.participant = factory.create_participant(0, self.participant_qos)

        # Register Request type
        self.request_data_type = CalculatorService.CalculatorRequestPubSubType()
        self.request_data_type.setName("CalculatorRequest")
        self.request_type_support = fastdds.TypeSupport(self.request_data_type)
        self.participant.register_type(self.request_type_support)

        # Register Response type
        self.response_data_type = CalculatorService.CalculatorResponsePubSubType()
        self.response_data_type.setName("CalculatorResponse")
        self.response_type_support = fastdds.TypeSupport(self.response_data_type)
        self.participant.register_type(self.response_type_support)

        # Create Topics
        self.topic_qos = fastdds.TopicQos()
        self.participant.get_default_topic_qos(self.topic_qos)
        self.request_topic = self.participant.create_topic(
            "CalculatorServiceRequest", self.request_data_type.getName(), self.topic_qos)
        self.response_topic = self.participant.create_topic(
            "CalculatorServiceResponse", self.response_data_type.getName(), self.topic_qos)

        # Create Publisher
        self.publisher_qos = fastdds.PublisherQos()
        self.participant.get_default_publisher_qos(self.publisher_qos)
        self.publisher = self.participant.create_publisher(self.publisher_qos)

        # Create Subscriber
        self.subscriber_qos = fastdds.SubscriberQos()
        self.participant.get_default_subscriber_qos(self.subscriber_qos)
        self.subscriber = self.participant.create_subscriber(self.subscriber_qos)

        # Create DataWriter for requests
        self.writer_qos = fastdds.DataWriterQos()
        self.publisher.get_default_datawriter_qos(self.writer_qos)
        self.request_writer = self.publisher.create_datawriter(
            self.request_topic, self.writer_qos, None)

        # Create DataReader for responses
        self.response_listener = ResponseListener()
        self.reader_qos = fastdds.DataReaderQos()
        self.subscriber.get_default_datareader_qos(self.reader_qos)
        self.response_reader = self.subscriber.create_datareader(
            self.response_topic, self.reader_qos, self.response_listener)

    def delete(self):
        factory = fastdds.DomainParticipantFactory.get_instance()
        self.participant.delete_contained_entities()
        factory.delete_participant(self.participant)

    def calculate(self, operand1, operand2, operation):
        # Prepare request
        request = CalculatorService.CalculatorRequest()
        request.operand1(operand1)
        request.operand2(operand2)
        request.operation(operation)

        # Reset listener
        self.response_listener.response_received = False
        self.response_listener.response_data = None

        # Send request
        operation_str = ["+", "-", "*", "/"][operation]
        print(f"Sending request: {operand1} {operation_str} {operand2}")
        self.request_writer.write(request)

        # Wait for response
        timeout = 5.0  # 5 seconds timeout
        start_time = time.time()
        while time.time() - start_time < timeout:
            if self.response_listener.response_received:
                response = self.response_listener.response_data
                if response.success():
                    print(f"Received response: result = {response.result()}")
                else:
                    print(f"Received error: {response.error_message()}")
                return response.result() if response.success() else None
            time.sleep(0.1)

        print("ERROR: Timeout waiting for response")
        return None

    def run(self):
        print("\nTesting Calculator Service:")
        print("-" * 40)
        
        # Test addition
        result = self.calculate(10.0, 5.0, CalculatorService.Operation.ADD)
        time.sleep(0.5)
        
        # Test subtraction
        result = self.calculate(10.0, 5.0, CalculatorService.Operation.SUBTRACT)
        time.sleep(0.5)
        
        # Test multiplication
        result = self.calculate(10.0, 5.0, CalculatorService.Operation.MULTIPLY)
        time.sleep(0.5)
        
        # Test division
        result = self.calculate(10.0, 5.0, CalculatorService.Operation.DIVIDE)
        time.sleep(0.5)
        
        # Test division by zero
        result = self.calculate(10.0, 0.0, CalculatorService.Operation.DIVIDE)
        time.sleep(0.5)

def main():
    print("Starting Calculator Service Client...")
    
    client = CalculatorServiceClient()
    time.sleep(1)  # Wait for server to be ready
    client.run()
    client.delete()
    
    print("Client finished")

if __name__ == "__main__":
    main()
