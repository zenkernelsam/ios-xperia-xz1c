// __ZN6snappy13RawUncompressEPKcmPc @ 0x1004b72a4
__int64 __fastcall snappy::RawUncompress(snappy *this, const char *a2, __int64 a3, char *a4)
{
  __int64 v4; // x19
  _QWORD v6[3]; // [xsp+8h] [xbp-28h] BYREF

  v6[0] = off_1007348C8;
  v6[1] = this;
  v6[2] = a2;
  v4 = snappy::RawUncompress(v6, a3);
  snappy::ByteArraySource::~ByteArraySource((snappy::ByteArraySource *)v6);
  return v4;
}
