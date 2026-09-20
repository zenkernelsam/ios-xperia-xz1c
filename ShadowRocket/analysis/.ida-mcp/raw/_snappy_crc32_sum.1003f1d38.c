// _snappy_crc32_sum @ 0x1003f1d38
__int64 __fastcall snappy_crc32_sum(unsigned int a1, const unsigned __int8 *a2, __int64 a3, unsigned __int64 a4)
{
  unsigned __int64 v4; // t2

  HIDWORD(v4) = crc32c_extend(0, a1, a2, a4);
  LODWORD(v4) = HIDWORD(v4);
  return (unsigned int)(v4 >> 15) - 1568478504;
}
