// _verify_simple_new_obfs @ 0x1004a21e4
_QWORD *verify_simple_new_obfs()
{
  _QWORD *v0; // x19

  v0 = new_obfs();
  v0[9] = calloc(1u, 0x10u);
  return v0;
}
