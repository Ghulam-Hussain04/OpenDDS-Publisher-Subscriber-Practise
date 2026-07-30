#include "MessengerTypeSupportImpl.h"
#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/WaitSet.h>
#include <ace/OS_NS_unistd.h>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
  try {
    // Initialize DomainParticipantFactory
    DDS::DomainParticipantFactory_var dpf =
        TheParticipantFactoryWithArgs(argc, argv);

    // Create DomainParticipant on domain 42
    DDS::DomainParticipant_var participant = dpf->create_participant(
        42, PARTICIPANT_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!participant) {
      std::cerr << "create_participant failed." << std::endl;
      return 1;
    }

    // Register the Messenger::Message type
    Messenger::MessageTypeSupport_var ts = new Messenger::MessageTypeSupportImpl;
    if (ts->register_type(participant, "") != DDS::RETCODE_OK) {
      std::cerr << "register_type failed." << std::endl;
      return 1;
    }

    // Create the topic (must match subscriber's topic name exactly)
    CORBA::String_var type_name = ts->get_type_name();
    DDS::Topic_var topic = participant->create_topic(
        "Movie Discussion List", type_name, TOPIC_QOS_DEFAULT, 0,
        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!topic) {
      std::cerr << "create_topic failed." << std::endl;
      return 1;
    }

    // Create the DDS Publisher entity
    DDS::Publisher_var publisher = participant->create_publisher(
        PUBLISHER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!publisher) {
      std::cerr << "create_publisher failed." << std::endl;
      return 1;
    }

    // Create DataWriter for the topic
    DDS::DataWriter_var writer = publisher->create_datawriter(
        topic, DATAWRITER_QOS_DEFAULT, 0,
        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!writer) {
      std::cerr << "create_datawriter failed." << std::endl;
      return 1;
    }

    // Narrow to the typed DataWriter
    Messenger::MessageDataWriter_var message_writer =
        Messenger::MessageDataWriter::_narrow(writer);
    if (!message_writer) {
      std::cerr << "_narrow failed." << std::endl;
      return 1;
    }

    // Wait for a subscriber to connect before sending
    DDS::StatusCondition_var condition = writer->get_statuscondition();
    condition->set_enabled_statuses(DDS::PUBLICATION_MATCHED_STATUS);

    DDS::WaitSet_var ws = new DDS::WaitSet;
    ws->attach_condition(condition);

    std::cout << "Waiting for subscriber..." << std::endl;

    DDS::ConditionSeq conditions;
    DDS::Duration_t timeout = { 60, 0 };  // wait up to 60 seconds
    DDS::ReturnCode_t wait_ret = ws->wait(conditions, timeout);
    ws->detach_condition(condition);

    if (wait_ret != DDS::RETCODE_OK) {
      std::cerr << "WARNING: No subscriber matched within 60 seconds." << std::endl;
      std::cerr << "Messages may be lost. Continuing anyway..." << std::endl;
    } else {
      std::cout << "Subscriber matched!" << std::endl;
    }

    // Prepare the message template
    Messenger::Message message;
    message.from       = "Console Publisher";
    message.subject    = "User Input";
    message.subject_id = 1;
    message.count      = 0;

    std::cout << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << " Publisher ready!                       " << std::endl;
    std::cout << " Type a message and press Enter to send." << std::endl;
    std::cout << " Type 'quit' to exit.                   " << std::endl;
    std::cout << "========================================" << std::endl;

    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
      if (line == "quit" || line == "exit") break;
      if (line.empty()) continue;

      message.text = line.c_str();
      message.count++;

      DDS::ReturnCode_t ret = message_writer->write(message, DDS::HANDLE_NIL);
      if (ret != DDS::RETCODE_OK) {
        std::cerr << "ERROR: write() failed with status " << ret << std::endl;
      } else {
        std::cout << "[Sent #" << message.count << "] " << line << std::endl;
      }
    }

    std::cout << "Shutting down publisher..." << std::endl;

    // Clean up DDS entities
    participant->delete_contained_entities();
    dpf->delete_participant(participant);
    TheServiceParticipant->shutdown();

  } catch (const CORBA::Exception& e) {
    e._tao_print_exception("Exception caught in main():");
    return 1;
  }
  return 0;
}