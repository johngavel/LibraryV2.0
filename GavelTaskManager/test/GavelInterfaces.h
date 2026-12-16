#ifndef __GAVEL_TASKMANAGER_TEST_GAVELINTERFACES_H
#define __GAVEL_TASKMANAGER_TEST_GAVELINTERFACES_H
class BackendPinSetup {
public:
  virtual bool addReservePin(unsigned int deviceIdx, int pin, const char* note) = 0;
  virtual bool addAvailablePin(unsigned int deviceIdx, int pin) = 0;
};
#endif // __GAVEL_TASKMANAGER_TEST_GAVELINTERFACES_H
