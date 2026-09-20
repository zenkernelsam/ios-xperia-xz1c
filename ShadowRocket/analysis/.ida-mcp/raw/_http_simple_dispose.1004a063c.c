// _http_simple_dispose @ 0x1004a063c
void __fastcall http_simple_dispose(_QWORD *a1)
{
  _QWORD *v2; // x20
  void *v3; // x0

  v2 = (_QWORD *)a1[9];
  v3 = (void *)v2[1];
  if ( v3 )
    free(v3);
  free(v2);
  dispose_obfs(a1);
}
