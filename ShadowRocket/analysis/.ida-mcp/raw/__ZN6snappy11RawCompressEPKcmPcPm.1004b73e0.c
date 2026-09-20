// __ZN6snappy11RawCompressEPKcmPcPm @ 0x1004b73e0
void __fastcall snappy::RawCompress(snappy *this, const char *a2, __int64 a3, char *a4, unsigned __int64 *a5)
{
  void (__fastcall **v7)(snappy::UncheckedByteArraySink *__hidden); // [xsp+8h] [xbp-38h] BYREF
  __int64 v8; // [xsp+10h] [xbp-30h]
  _QWORD v9[3]; // [xsp+18h] [xbp-28h] BYREF

  v9[0] = off_1007348C8;
  v9[1] = this;
  v9[2] = a2;
  v7 = off_100734918;
  v8 = a3;
  snappy::Compress((__int64)v9, (__int64)&v7);
  *(_QWORD *)a4 = v8 - a3;
  snappy::UncheckedByteArraySink::~UncheckedByteArraySink((snappy::UncheckedByteArraySink *)&v7);
  snappy::ByteArraySource::~ByteArraySource((snappy::ByteArraySource *)v9);
}
