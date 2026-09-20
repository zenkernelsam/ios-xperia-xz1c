// _tls12_ticket_auth_dispose @ 0x1004a1688
void __fastcall tls12_ticket_auth_dispose(_QWORD *a1)
{
  __int64 v2; // x20
  void *v3; // x0

  v2 = a1[9];
  if ( *(_QWORD *)v2 )
  {
    free(*(void **)v2);
    *(_QWORD *)v2 = 0;
  }
  v3 = *(void **)(v2 + 8);
  if ( v3 )
    free(v3);
  free((void *)v2);
  dispose_obfs(a1);
}
