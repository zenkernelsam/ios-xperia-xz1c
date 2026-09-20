// _auth_chain_b_new_obfs @ 0x10049decc
__int64 auth_chain_b_new_obfs()
{
  __int64 v0; // x19
  _QWORD *v1; // x0

  v0 = new_obfs();
  v1 = calloc(1u, 0xF0u);
  *(_QWORD *)(v0 + 72) = v1;
  v1[3] = 0x100000001LL;
  v1[4] = "auth_chain_b";
  return v0;
}
