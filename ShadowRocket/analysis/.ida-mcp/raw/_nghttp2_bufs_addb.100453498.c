// _nghttp2_bufs_addb @ 0x100453498
__int64 __fastcall nghttp2_bufs_addb(__int64 a1, char a2)
{
  __int64 v3; // x8
  _BYTE *v4; // x9
  __int64 result; // x0

  v3 = *(_QWORD *)(a1 + 8);
  v4 = *(_BYTE **)(v3 + 32);
  if ( *(_BYTE **)(v3 + 16) != v4 )
    goto LABEL_2;
  result = sub_100453408(a1);
  if ( !(_DWORD)result )
  {
    v3 = *(_QWORD *)(a1 + 8);
    v4 = *(_BYTE **)(v3 + 32);
LABEL_2:
    *(_QWORD *)(v3 + 32) = v4 + 1;
    *v4 = a2;
    return 0;
  }
  return result;
}
