#!/usr/bin/env python3

import sys
import time
import fastdds
import RobotAction

DESCRIPTION = """Robot Action Client example for Fast DDS python bindings"""
USAGE = ('python3 action_client.py')

class FeedbackListener(fastdds.DataReaderListener):
    def __init__(self):
        super().__init__()

    def on_subscription_matched(self, datareader, info):
        if (0 < info.current_count_change):
            print("Feedback reader matched")
        else:
            print("Feedback reader unmatched")

    def on_data_available(self, reader):
        info = fastdds.SampleInfo()
        data = RobotAction.RobotFeedback()
        reader.take_next_sample(data, info)
        
        if info.valid_data:
            print(f"Feedback: x={data.current_x():.2f}, "
                  f"y={data.current_y():.2f}, "
                  f"progress={data.progress_percent():.1f}%")

class ResultListener(fastdds.DataReaderListener):
    def __init__(self):
        super().__init__()
        self.result_received = False
        self.result_data = None

    def on_subscription_matched(self, datareader, info):
        if (0 < info.current_count_change):
            print("Result reader matched")
        else:
            print("Result reader unmatched")

    def on_data_available(self, reader):
        info = fastdds.SampleInfo()
        data = RobotAction.RobotResult()
        reader.take_next_sample(data, info)
        
        if info.valid_data:
            self.result_data = data
            self.result_received = True

class RobotActionClient:
    def __init__(self):
        factory = fastdds.DomainParticipantFactory.get_instance()
        self.participant_qos = fastdds.DomainParticipantQos()
        factory.get_default_participant_qos(self.participant_qos)
        self.participant_qos.name("RobotActionClient")
        self.participant = factory.create_participant(0, self.participant_qos)

        # Register Goal type
        self.goal_data_type = RobotAction.RobotGoalPubSubType()
        self.goal_data_type.setName("RobotGoal")
        self.goal_type_support = fastdds.TypeSupport(self.goal_data_type)
        self.participant.register_type(self.goal_type_support)

        # Register Feedback type
        self.feedback_data_type = RobotAction.RobotFeedbackPubSubType()
        self.feedback_data_type.setName("RobotFeedback")
        self.feedback_type_support = fastdds.TypeSupport(self.feedback_data_type)
        self.participant.register_type(self.feedback_type_support)

        # Register Result type
        self.result_data_type = RobotAction.RobotResultPubSubType()
        self.result_data_type.setName("RobotResult")
        self.result_type_support = fastdds.TypeSupport(self.result_data_type)
        self.participant.register_type(self.result_type_support)

        # Create Topics
        self.topic_qos = fastdds.TopicQos()
        self.participant.get_default_topic_qos(self.topic_qos)
        self.goal_topic = self.participant.create_topic(
            "RobotActionGoal", self.goal_data_type.getName(), self.topic_qos)
        self.feedback_topic = self.participant.create_topic(
            "RobotActionFeedback", self.feedback_data_type.getName(), self.topic_qos)
        self.result_topic = self.participant.create_topic(
            "RobotActionResult", self.result_data_type.getName(), self.topic_qos)

        # Create Publisher
        self.publisher_qos = fastdds.PublisherQos()
        self.participant.get_default_publisher_qos(self.publisher_qos)
        self.publisher = self.participant.create_publisher(self.publisher_qos)

        # Create Subscriber
        self.subscriber_qos = fastdds.SubscriberQos()
        self.participant.get_default_subscriber_qos(self.subscriber_qos)
        self.subscriber = self.participant.create_subscriber(self.subscriber_qos)

        # Create DataWriter for goals
        self.writer_qos = fastdds.DataWriterQos()
        self.publisher.get_default_datawriter_qos(self.writer_qos)
        self.goal_writer = self.publisher.create_datawriter(
            self.goal_topic, self.writer_qos, None)

        # Create DataReaders for feedback and result
        self.feedback_listener = FeedbackListener()
        self.result_listener = ResultListener()
        self.reader_qos = fastdds.DataReaderQos()
        self.subscriber.get_default_datareader_qos(self.reader_qos)
        self.feedback_reader = self.subscriber.create_datareader(
            self.feedback_topic, self.reader_qos, self.feedback_listener)
        self.result_reader = self.subscriber.create_datareader(
            self.result_topic, self.reader_qos, self.result_listener)

    def delete(self):
        factory = fastdds.DomainParticipantFactory.get_instance()
        self.participant.delete_contained_entities()
        factory.delete_participant(self.participant)

    def send_goal(self, target_x, target_y, target_theta):
        # Prepare goal
        goal = RobotAction.RobotGoal()
        goal.target_x(target_x)
        goal.target_y(target_y)
        goal.target_theta(target_theta)

        # Reset listener
        self.result_listener.result_received = False
        self.result_listener.result_data = None

        # Send goal
        print(f"\nSending goal: target_x={target_x}, target_y={target_y}, "
              f"target_theta={target_theta}")
        self.goal_writer.write(goal)

        # Monitor feedback and result
        timeout = 10.0  # 10 seconds timeout
        start_time = time.time()

        while time.time() - start_time < timeout:
            if self.result_listener.result_received:
                result = self.result_listener.result_data
                if result.success():
                    print(f"\nResult: SUCCESS")
                    print(f"  Final position: x={result.final_x():.2f}, "
                          f"y={result.final_y():.2f}, "
                          f"theta={result.final_theta():.2f}")
                    print(f"  Message: {result.message()}")
                else:
                    print(f"\nResult: FAILED")
                    print(f"  Message: {result.message()}")
                return result.success()

            time.sleep(0.1)

        print("ERROR: Timeout waiting for result")
        return False

    def run(self):
        print("\nTesting Robot Action:")
        print("-" * 40)
        
        # Test action 1
        success = self.send_goal(5.0, 3.0, 1.57)  # Move to (5, 3) with theta=1.57
        time.sleep(1)
        
        # Test action 2
        success = self.send_goal(10.0, 0.0, 0.0)  # Move to (10, 0) with theta=0

def main():
    print("Starting Robot Action Client...")
    
    client = RobotActionClient()
    time.sleep(1)  # Wait for server to be ready
    client.run()
    client.delete()
    
    print("\nClient finished")

if __name__ == "__main__":
    main()
