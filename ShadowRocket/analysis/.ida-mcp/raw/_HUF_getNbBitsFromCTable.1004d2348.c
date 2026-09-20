// _HUF_getNbBitsFromCTable @ 0x1004d2348
__int64 __fastcall HUF_getNbBitsFromCTable(__int64 a1, unsigned int a2)
{
  if ( *(unsigned __int8 *)(a1 + 1) >= a2 )
    return *(unsigned __int8 *)(a1 + 8LL * a2 + 8);
  else
    return 0;
}
