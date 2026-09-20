// _magicsock_set_private_key @ 0x10039d9d0
__int64 __fastcall magicsock_set_private_key(_OWORD *a1, _OWORD *a2)
{
  bool v2; // zf
  __int64 v3; // x19
  __int128 v4; // q1

  if ( a1 )
    v2 = a2 == 0;
  else
    v2 = 1;
  v3 = !v2;
  if ( !v2 )
  {
    v4 = a2[1];
    *a1 = *a2;
    a1[1] = v4;
    sub_1002B8824(a1 + 2, a2, "\t");
  }
  return v3;
}
