// _xchacha20poly1305_encrypt @ 0x100393264
__int64 __fastcall xchacha20poly1305_encrypt(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v12; // x24
  _BYTE v14[32]; // [xsp+8h] [xbp-58h] BYREF

  v12 = *(_QWORD *)(a6 + 16);
  sub_1002AB8FC(v14, a6, a7);
  chacha20poly1305_encrypt(a1, a2, a3, a4, a5, v12, (__int64)v14);
  return sub_1002DC078(v14, 32);
}
