// _auth_simple_new_obfs @ 0x10049b5b0
__int64 auth_simple_new_obfs()
{
  __int64 v0; // x19
  _QWORD *v1; // x0

  v0 = new_obfs();
  v1 = malloc(0x50u);
  *(_QWORD *)(v0 + 72) = v1;
  v1[2] = 0;
  *((_DWORD *)v1 + 2) = 0;
  *v1 = 0;
  v1[3] = 0x100000001LL;
  *(_QWORD *)((char *)v1 + 60) = 0;
  *(_QWORD *)((char *)v1 + 68) = 0;
  *(_QWORD *)((char *)v1 + 52) = 0;
  v1[4] = "";
  v1[5] = 0;
  return v0;
}
