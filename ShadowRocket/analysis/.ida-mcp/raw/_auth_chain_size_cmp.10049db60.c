// _auth_chain_size_cmp @ 0x10049db60
__int64 __fastcall auth_chain_size_cmp(_DWORD *a1, _DWORD *a2)
{
  unsigned int v2; // w8

  if ( *a1 < *a2 )
    v2 = -1;
  else
    v2 = 1;
  if ( *a1 == *a2 )
    return 0;
  else
    return v2;
}
