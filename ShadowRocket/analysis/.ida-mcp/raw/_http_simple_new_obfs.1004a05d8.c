// _http_simple_new_obfs @ 0x1004a05d8
__int64 http_simple_new_obfs()
{
  __int64 v0; // x19

  v0 = new_obfs();
  *(_QWORD *)(v0 + 72) = calloc(1u, 0x10u);
  if ( dword_100800FF0 == -1 )
    dword_100800FF0 = xorshift128plus() % 0xCuLL;
  return v0;
}
