// _auth_simple_dispose @ 0x10049b6f4
void __fastcall auth_simple_dispose(_QWORD *a1)
{
  _QWORD *v2; // x20
  void *v3; // x0
  void *v4; // x0

  v2 = (_QWORD *)a1[9];
  v3 = (void *)v2[2];
  if ( v3 )
  {
    free(v3);
    v2[2] = 0;
  }
  v4 = (void *)v2[5];
  if ( v4 )
    free(v4);
  free(v2);
  a1[9] = 0;
  dispose_obfs(a1);
}
