// _OpenSSLSetIOFuncs @ 0x100231690
__int64 __fastcall OpenSSLSetIOFuncs(__int64 a1, __int64 a2, __int64 a3)
{
  *(_QWORD *)(a1 + 32) = a2;
  *(_QWORD *)(a1 + 40) = a3;
  return 0;
}
