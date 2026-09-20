// sub_1000EAC88 @ 0x1000eac88
__int64 __fastcall sub_1000EAC88(char *a1)
{
  __int64 v2; // x19

  if ( !a1 )
    return 6;
  v2 = 0;
  while ( strcasecmp(a1, off_1007E7A60[v2]) )
  {
    if ( ++v2 == 48 )
      return 6;
  }
  return v2;
}
