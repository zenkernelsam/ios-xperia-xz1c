// _xchacha20poly1305_decrypt @ 0x100393314
__int64 __fastcall xchacha20poly1305_decrypt(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v12; // x24
  __int64 v13; // x19
  _BYTE v15[32]; // [xsp+8h] [xbp-58h] BYREF

  v12 = *(_QWORD *)(a6 + 16);
  sub_1002AB8FC(v15, a6, a7);
  v13 = chacha20poly1305_decrypt(a1, a2, a3, a4, a5, v12, (__int64)v15);
  sub_1002DC078(v15, 32);
  return v13;
}
