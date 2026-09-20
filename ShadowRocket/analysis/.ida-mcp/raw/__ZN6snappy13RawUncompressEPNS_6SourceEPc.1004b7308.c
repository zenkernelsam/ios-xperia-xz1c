// __ZN6snappy13RawUncompressEPNS_6SourceEPc @ 0x1004b7308
bool __fastcall snappy::RawUncompress(__int64 a1, __int64 a2)
{
  _BOOL8 v4; // x19
  __int64 v7; // [xsp+18h] [xbp-48h]
  unsigned int v8; // [xsp+24h] [xbp-3Ch] BYREF
  _QWORD v9[5]; // [xsp+28h] [xbp-38h] BYREF

  memset(&v9[1], 0, 21);
  v9[0] = a1;
  v8 = 0;
  v4 = (sub_1004B6E90(v9, &v8) & 1) != 0
    && ((*(void (__fastcall **)(__int64))(*(_QWORD *)a1 + 16LL))(a1),
        v7 = a2 + v8,
        sub_1004B758C((snappy::SnappyDecompressor *)v9),
        BYTE4(v9[3]) == 1)
    && a2 == v7;
  (*(void (__fastcall **)(_QWORD, _QWORD))(*(_QWORD *)v9[0] + 32LL))(v9[0], LODWORD(v9[3]));
  return v4;
}
