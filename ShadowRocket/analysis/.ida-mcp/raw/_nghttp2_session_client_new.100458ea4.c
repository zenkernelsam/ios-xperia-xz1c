// _nghttp2_session_client_new @ 0x100458ea4 size=0x4c
__int64 __fastcall nghttp2_session_client_new(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  __int64 v5; // x8
  __int64 v6; // [xsp+8h] [xbp-18h] BYREF

  result = sub_100458EF0(&v6, a2, a3, 0, 0, 0);
  if ( !(_DWORD)result )
  {
    v5 = v6;
    *(_DWORD *)(v6 + 2608) = 1;
    *a1 = v5;
  }
  return result;
}