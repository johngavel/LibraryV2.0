#include "../src/digitalfile.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

class MockFile : public DigitalFile {
public:
  MockFile(const char* n) : name_(n) {}
  int size() override { return static_cast<int>(len_); }
  int read(unsigned char* buf, int __size) override {
    int avail = static_cast<int>(len_ - pos_);
    int n = (__size < avail) ? __size : avail;
    if (n > 0) {
      std::memcpy(buf, data_ + pos_, n);
      pos_ += n;
    }
    return n;
  }
  operator bool() const override { return open_; }
  bool isOpen() const override { return open_; }
  const char* name() const override { return name_; }
  bool open(FileMode mode = READ_MODE) override {
    _mode = mode;
    open_ = true;
    pos_ = 0;
    return true;
  }
  bool reset() override {
    pos_ = 0;
    return true;
  }
  void close() override { open_ = false; }
  int available() override { return static_cast<int>(len_ - pos_); }
  int read() override { return (pos_ < len_) ? data_[pos_++] : -1; }
  int peek() override { return (pos_ < len_) ? data_[pos_] : -1; }
  void flush() override {}
  size_t write(const unsigned char* buffer, size_t __size) override {
    size_t cap = sizeof(data_) - len_;
    size_t n = (__size < cap) ? __size : cap;
    std::memcpy(data_ + len_, buffer, n);
    len_ += n;
    return n;
  }
  size_t write(unsigned char c) override { return write(&c, 1); }

private:
  const char* name_;
  unsigned char data_[32] = {0};
  size_t len_ = 0;
  size_t pos_ = 0;
  bool open_ = false;
};

class MockDir : public DigitalDirectory {
public:
  MockDir(const char* n, DigitalFile* f) : name_(n), file_(f) {}
  DigitalBase* getNextFile() override { return (idx_++ == 0) ? file_ : nullptr; }
  void rewindDirectory() override { idx_ = 0; }
  const char* name() const override { return name_; }
  DigitalFile* open(const char* /*name*/, FileMode mode = READ_MODE) override {
    file_->open(mode);
    return file_;
  }
  DigitalDirectory* getDirectory(const char* /*name*/) override { return nullptr; }
  DigitalBase* getFile(const char* /*path*/) override { return file_; }
  void close() override {}

private:
  const char* name_;
  DigitalFile* file_;
  int idx_ = 0;
};

int main() {
  MockFile file("test.txt");
  assert(!file.isDirectory());
  assert(!file.isAPI());
  assert(file.getPermission() == READ_ONLY);
  file.setPermission(READ_WRITE);
  assert(file.getPermission() == READ_WRITE);

  assert(file.open(WRITE_MODE));
  assert(file.getMode() == WRITE_MODE);
  assert(file.isOpen());
  assert(static_cast<bool>(file));
  assert(file.write(reinterpret_cast<const unsigned char*>("abc"), 3) == 3);
  assert(file.size() == 3);
  assert(file.reset());
  assert(file.peek() == 'a');
  assert(file.read() == 'a');

  unsigned char buf[4] = {0};
  assert(file.read(buf, 4) == 2);
  assert(memcmp(buf, "bc", 2) == 0);
  file.close();
  assert(!file.isOpen());

  MockDir root("root", nullptr);
  MockDir sub("sub", &file);
  sub.setParent(&root);
  assert(sub.isDirectory());
  assert(sub.getParent() == &root);
  assert(!sub.DigitalDirectory::open(READ_MODE));
  assert(sub.getNextFile() == &file);
  assert(sub.getNextFile() == nullptr);
  assert(sub.reset());
  assert(sub.getNextFile() == &file);

  printf("digitalfiletest passed\n");
  return 0;
}
