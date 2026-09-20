// _OpenSSLEnableReality @ 0x100230390
__int64 __fastcall OpenSSLEnableReality(__int64 result, __int128 *a2, const char *a3, __int64 a4)
{
  _QWORD *v7; // x19
  __int64 v8; // x8
  __int128 v9; // q0
  char v10; // w8
  int v11; // [xsp+24h] [xbp-2Ch] BYREF
  int v12; // [xsp+28h] [xbp-28h] BYREF
  int v13; // [xsp+2Ch] [xbp-24h] BYREF

  v7 = (_QWORD *)result;
  v8 = *(_QWORD *)(result + 24);
  if ( !v8 )
  {
    *(_QWORD *)(result + 24) = malloc(0x50u);
    result = sub_10035F570(*v7, sub_100230474);
    v8 = v7[3];
  }
  v9 = *a2;
  *(_OWORD *)(v8 + 52) = a2[1];
  *(_OWORD *)(v8 + 36) = v9;
  *(_QWORD *)(v7[3] + 72LL) = a4;
  if ( a3 && (result = sscanf(a3, "%u.%u.%u", &v13, &v12, &v11), (_DWORD)result == 3) )
  {
    v10 = v13;
  }
  else
  {
    v11 = 11;
    v12 = 7;
    v10 = 26;
  }
  *(_BYTE *)v7[3] = v10;
  *(_BYTE *)(v7[3] + 1LL) = v12;
  *(_BYTE *)(v7[3] + 2LL) = v11;
  *(_BYTE *)(v7[3] + 3LL) = 0;
  return result;
}
