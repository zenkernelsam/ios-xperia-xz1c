// _tls12_ticket_auth_new_obfs @ 0x1004a160c
_QWORD *tls12_ticket_auth_new_obfs()
{
  _QWORD *v0; // x19

  v0 = new_obfs();
  v0[9] = calloc(1u, 0x20u);
  return v0;
}
