// _ssh_dh_free @ 0x1003ff364
void __fastcall ssh_dh_free(__int64 *a1)
{
  __int64 v2; // x0
  __int64 v3; // x0
  __int64 v4; // x0

  if ( a1 )
  {
    v2 = *a1;
    if ( v2 )
      sub_100251C98(v2);
    v3 = a1[1];
    if ( v3 )
      sub_100251C98(v3);
    if ( a1[2] )
      sub_100251D0C();
    v4 = a1[3];
    if ( v4 )
      sub_100251C98(v4);
    if ( a1[4] )
      sub_100253494();
    free(a1);
  }
}
