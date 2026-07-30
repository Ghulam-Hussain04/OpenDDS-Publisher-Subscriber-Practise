#include "MessengerTypeSupportImpl.h"
#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Qos_Helper.h>
#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/LocalObject.h>
#include <ace/OS_NS_unistd.h>
#include <iostream>

class DataReaderListenerImpl
    : public virtual OpenDDS::DCPS::LocalObject<DDS::DataReaderListener>
{
public:
  virtual void on_data_available(DDS::DataReader_ptr reader)
  {
    Messenger::MessageDataReader_var reader_i =
        Messenger::MessageDataReader::_narrow(reader);
    if (!reader_i) {
      std::cerr << "_narrow failed." << std::endl;
      return;
    }

    Messenger::Message message;
    DDS::SampleInfo si;
    DDS::ReturnCode_t status = reader_i->take_next_sample(message, si);

    if (status == DDS::RETCODE_OK) {
      if (si.valid_data) {
        std::cout << "Received from [" << message.from << "]: "
                   << message.text << " (count=" << message.count << ")"
                   << std::endl;
      }
    } else if (status == DDS::RETCODE_NO_DATA) {
      // no-op
    } else {
      std::cerr << "take_next_sample failed with status " << status << std::endl;
    }
  }

  virtual void on_requested_deadline_missed(DDS::DataReader_ptr, const DDS::RequestedDeadlineMissedStatus&) {}
  virtual void on_requested_incompatible_qos(DDS::DataReader_ptr, const DDS::RequestedIncompatibleQosStatus&) {}
  virtual void on_liveliness_changed(DDS::DataReader_ptr, const DDS::LivelinessChangedStatus&) {}
  virtual void on_subscription_matched(DDS::DataReader_ptr, const DDS::SubscriptionMatchedStatus&) {}
  virtual void on_sample_rejected(DDS::DataReader_ptr, const DDS::SampleRejectedStatus&) {}
  virtual void on_sample_lost(DDS::DataReader_ptr, const DDS::SampleLostStatus&) {}
};

int main(int argc, char* argv[])
{
  try {
    DDS::DomainParticipantFactory_var dpf = TheParticipantFactoryWithArgs(argc, argv);

    DDS::DomainParticipant_var participant = dpf->create_participant(
        42, PARTICIPANT_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!participant) {
      std::cerr << "create_participant failed." << std::endl;
      return 1;
    }

    Messenger::MessageTypeSupport_var ts = new Messenger::MessageTypeSupportImpl;
    if (ts->register_type(participant, "") != DDS::RETCODE_OK) {
      std::cerr << "register_type failed." << std::endl;
      return 1;
    }

    CORBA::String_var type_name = ts->get_type_name();
    DDS::Topic_var topic = participant->create_topic(
        "Movie Discussion List", type_name, TOPIC_QOS_DEFAULT, 0,
        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!topic) {
      std::cerr << "create_topic failed." << std::endl;
      return 1;
    }

    DDS::Subscriber_var subscriber = participant->create_subscriber(
        SUBSCRIBER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!subscriber) {
      std::cerr << "create_subscriber failed." << std::endl;
      return 1;
    }

    DDS::DataReaderListener_var listener = new DataReaderListenerImpl;

    DDS::DataReader_var reader = subscriber->create_datareader(
        topic, DATAREADER_QOS_DEFAULT, listener,
        OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!reader) {
      std::cerr << "create_datareader failed." << std::endl;
      return 1;
    }

    std::cout << "========================================" << std::endl;
    std::cout << " Subscriber running.                    " << std::endl;
    std::cout << " Waiting for messages...                " << std::endl;
    std::cout << " Press Enter to exit.                   " << std::endl;
    std::cout << "========================================" << std::endl;

    std::cin.get();  // Block until user presses Enter

    participant->delete_contained_entities();
    dpf->delete_participant(participant);
    TheServiceParticipant->shutdown();
  } catch (const CORBA::Exception& e) {
    e._tao_print_exception("Exception caught in main():");
    return 1;
  }
  return 0;
}