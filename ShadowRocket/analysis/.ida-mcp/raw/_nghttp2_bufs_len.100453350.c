// _nghttp2_bufs_len @ 0x100453350
__int64 __fastcall nghttp2_bufs_len(_QWORD *a1)
{
  _QWORD *v1; // x8
  __int64 result; // x0

  v1 = (_QWORD *)*a1;
  if ( !*a1 )
    return 0;
  result = 0;
  do
  {
    result = result + v1[4] - v1[3];
    v1 = (_QWORD *)*v1;
  }
  while ( v1 );
  return result;
}
