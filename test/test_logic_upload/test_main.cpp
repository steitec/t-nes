// Host tests: USB upload protocol (CRC32, command lines, file names)
#include "UploadCmd.h"
#include <cstring>
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_crc32() {
  const char *s = "123456789";
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926, crc32Update(0, (const uint8_t *)s, strlen(s)));
  // in two parts
  uint32_t c = crc32Update(0, (const uint8_t *)s, 4);
  TEST_ASSERT_EQUAL_HEX32(0xCBF43926, crc32Update(c, (const uint8_t *)s + 4, 5));
}
void test_valid_names() {
  TEST_ASSERT_TRUE(uploadNameValid("Super Mario Bros. 3 (USA) (Rev 1).nes"));
  TEST_ASSERT_FALSE(uploadNameValid(""));
  TEST_ASSERT_FALSE(uploadNameValid("../x.nes"));
  TEST_ASSERT_FALSE(uploadNameValid("a/b.nes"));
  TEST_ASSERT_FALSE(uploadNameValid(".."));
  TEST_ASSERT_FALSE(uploadNameValid(std::string(201, 'a')));
}
void test_parse() {
  UploadCmd c = parseUploadLine("NESPUT 131088 0a1b2c3d Legend of Zelda, The (USA) (Rev 1).nes");
  TEST_ASSERT_EQUAL((int)UploadCmd::Put, (int)c.kind);
  TEST_ASSERT_EQUAL_UINT32(131088, c.size);
  TEST_ASSERT_EQUAL_HEX32(0x0a1b2c3d, c.crc);
  TEST_ASSERT_EQUAL_STRING("Legend of Zelda, The (USA) (Rev 1).nes", c.name.c_str());
  TEST_ASSERT_EQUAL((int)UploadCmd::List, (int)parseUploadLine("NESLS").kind);
  TEST_ASSERT_EQUAL((int)UploadCmd::Shot, (int)parseUploadLine("NESSHOT").kind);
  c = parseUploadLine("NESRM zelda.sav");
  TEST_ASSERT_EQUAL((int)UploadCmd::Remove, (int)c.kind);
  TEST_ASSERT_EQUAL_STRING("zelda.sav", c.name.c_str());
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("NESPUT abc 1 x").kind);
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("hello").kind);
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("NESPUT 10 zz x").kind);
}

void test_remote() {
  UploadCmd c = parseUploadLine("NESKEY 24,29 500");
  TEST_ASSERT_EQUAL((int)UploadCmd::Key, (int)c.kind);
  TEST_ASSERT_EQUAL_UINT32(500, c.size);
  TEST_ASSERT_EQUAL(2, (int)c.keys.size());
  TEST_ASSERT_EQUAL_UINT8(24, c.keys[0]);
  TEST_ASSERT_EQUAL_UINT8(29, c.keys[1]);
  c = parseUploadLine("NESKEY 1");
  TEST_ASSERT_EQUAL((int)UploadCmd::Key, (int)c.kind);
  TEST_ASSERT_EQUAL_UINT32(100, c.size); // default hold time
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("NESKEY 35 100").kind); // no such key
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("NESKEY x").kind);
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("NESKEY 1 99999").kind); // max 10 s
  c = parseUploadLine("NESNAV click");
  TEST_ASSERT_EQUAL((int)UploadCmd::NavCmd, (int)c.kind);
  TEST_ASSERT_EQUAL((int)Nav::Click, (int)c.nav);
  TEST_ASSERT_EQUAL((int)Nav::Up, (int)parseUploadLine("NESNAV up").nav);
  TEST_ASSERT_EQUAL((int)UploadCmd::None, (int)parseUploadLine("NESNAV sideways").kind);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_crc32);
  RUN_TEST(test_valid_names);
  RUN_TEST(test_parse);
  RUN_TEST(test_remote);
  return UNITY_END();
}
