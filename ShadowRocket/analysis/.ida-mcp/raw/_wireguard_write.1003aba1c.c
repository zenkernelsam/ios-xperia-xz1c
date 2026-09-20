// _wireguard_write @ 0x1003aba1c
__int64 __fastcall wireguard_write(__int64 a1, __int64 a2, unsigned int a3, __int64 a4, __int64 a5)
{
  __int64 v10; // x24
  __int64 v11; // x8
  bool v12; // zf
  __int64 v13; // x1
  _QWORD v15[2]; // [xsp+0h] [xbp-40h] BYREF

  v15[0] = 0;
  v15[1] = 0;
  if ( *(_BYTE *)(a1 + 408) != 1 )
    goto LABEL_15;
  v10 = a1 + 408;
  if ( (*(_BYTE *)(a1 + 409) & 1) == 0 )
  {
    v11 = 408;
    if ( !*(_QWORD *)(a1 + 520) )
    {
      v11 = 552;
      v10 = a1 + 552;
    }
    if ( (*(_BYTE *)(a1 + v11) & 1) == 0 )
      goto LABEL_15;
  }
  if ( (*(_BYTE *)(v10 + 1) & 1) != 0 || *(_QWORD *)(v10 + 112) )
  {
    if ( *(_BYTE *)(a1 + 212) == 1 )
    {
      if ( *(_DWORD *)(a1 + 256) )
        v12 = 0;
      else
        v12 = *(_DWORD *)(a1 + 252) == 0;
      if ( v12 )
        v13 = 180;
      else
        v13 = *(unsigned int *)(a1 + 256);
    }
    else
    {
      v13 = 180;
    }
    if ( wireguard_expired(*(_QWORD *)(v10 + 8), v13) || *(_QWORD *)(v10 + 56) > 0xFFFFFFFFFFFFDFFELL )
    {
      keypair_destroy(v10);
      LODWORD(v15[0]) = 2;
    }
    else
    {
      sub_1003ABB40(a1, a2, a3, a4, a5, v15);
    }
  }
  else
  {
LABEL_15:
    LODWORD(v15[0]) = 2;
  }
  return v15[0];
}
