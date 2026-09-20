// _llhttp__before_headers_complete @ 0x10041965c
__int64 __fastcall llhttp__before_headers_complete(__int64 a1)
{
  int v1; // w8
  bool v2; // zf

  if ( (~*(unsigned __int16 *)(a1 + 82) & 0x14) != 0 )
  {
    v2 = *(_BYTE *)(a1 + 73) == 5;
  }
  else
  {
    v1 = *(unsigned __int8 *)(a1 + 72);
    if ( v1 == 1 )
      goto LABEL_8;
    v2 = *(unsigned __int16 *)(a1 + 84) == 101;
  }
  LOBYTE(v1) = v2;
LABEL_8:
  *(_BYTE *)(a1 + 80) = v1;
  return 0;
}
