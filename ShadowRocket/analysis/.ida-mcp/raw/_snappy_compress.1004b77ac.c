// _snappy_compress @ 0x1004b77ac
__int64 __fastcall snappy_compress(snappy *a1, snappy *this, __int64 a3, char *a4)
{
  unsigned __int64 v8; // x23
  unsigned __int64 *v9; // x4

  v8 = *(_QWORD *)a4;
  if ( v8 < snappy::MaxCompressedLength((unsigned __int64)this) )
    return 2;
  snappy::RawCompress(a1, (const char *)this, a3, a4, v9);
  return 0;
}
