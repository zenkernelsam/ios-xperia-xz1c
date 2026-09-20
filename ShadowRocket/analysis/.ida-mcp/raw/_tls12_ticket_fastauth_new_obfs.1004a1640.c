// _tls12_ticket_fastauth_new_obfs @ 0x1004a1640
_QWORD *tls12_ticket_fastauth_new_obfs()
{
  _QWORD *v0; // x19
  _QWORD *v1; // x0

  v0 = new_obfs();
  v1 = malloc(0x20u);
  v0[9] = v1;
  v1[1] = 0;
  v1[2] = 0;
  *v1 = 0;
  *((_DWORD *)v1 + 6) = 0;
  *((_DWORD *)v1 + 7) = 1;
  return v0;
}
