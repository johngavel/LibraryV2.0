#include "../src/parameter.cpp"

#include <assert.h>
#include <stdio.h>
#include <string.h>

unsigned long micros() {
  return 0;
}

static void test_singleton_and_basic_operations() {
  ParameterList* list1 = ParameterList::get();
  ParameterList* list2 = LIST;
  assert(list1 != nullptr);
  assert(list1 == list2);

  list1->clear();
  assert(list1->getCount() == 0);

  char p1[] = "host";
  char v1[] = "192.168.1.10";
  char p2[] = "port";
  char v2[] = "8080";

  list1->addParameter(p1, v1);
  list1->addParameter(p2, v2);
  assert(list1->getCount() == 2);
  assert(strcmp(list1->getParameter(0), "host") == 0);
  assert(strcmp(list1->getValue(0), "192.168.1.10") == 0);
  assert(strcmp(list1->getParameter(1), "port") == 0);
  assert(strcmp(list1->getValue(1), "8080") == 0);

  list1->clear();
  assert(list1->getCount() == 0);
}

static void test_capacity_limit() {
  ParameterList* list = LIST;
  list->clear();

  char key[MAX_PARAMETER_LENGTH];
  char val[MAX_VALUE_LENGTH];
  for (int i = 0; i < MAX_PARAMETERS + 10; ++i) {
    snprintf(key, sizeof(key), "key_%d", i);
    snprintf(val, sizeof(val), "val_%d", i);
    list->addParameter(key, val);
  }

  assert(list->getCount() == MAX_PARAMETERS);
  assert(strcmp(list->getParameter(0), "key_0") == 0);
  assert(strcmp(list->getParameter(MAX_PARAMETERS - 1), "key_149") == 0);
  assert(strcmp(list->getValue(MAX_PARAMETERS - 1), "val_149") == 0);

  list->clear();
}

int main() {
  test_singleton_and_basic_operations();
  test_capacity_limit();

  printf("parametertest passed\n");
  return 0;
}
