// _xorshift128plus @ 0x1004a15a8
__int64 xorshift128plus()
{
  __int64 v0; // x9
  __int64 v1; // x11

  v0 = qword_100800FF8;
  v1 = qword_100801000;
  qword_100800FF8 = qword_100801000;
  qword_100801000 ^= ((unsigned __int64)qword_100801000 >> 26)
                   ^ ((v0 ^ (unsigned __int64)(v0 << 23)) >> 17)
                   ^ v0
                   ^ (v0 << 23);
  return qword_100801000 + v1;
}
