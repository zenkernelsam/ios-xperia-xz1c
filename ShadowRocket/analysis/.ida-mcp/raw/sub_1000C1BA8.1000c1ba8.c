// sub_1000C1BA8 @ 0x1000c1ba8
size_t __fastcall sub_1000C1BA8(__int64 a1, const char *a2, unsigned int a3)
{
  const char *v5; // x8
  size_t result; // x0

  *(_WORD *)(a1 + 17) = 3;
  *(_BYTE *)(a1 + 19) = 0;
  v5 = "";
  if ( a2 )
    v5 = a2;
  *(_QWORD *)a1 = v5;
  if ( a2 )
    result = strlen(a2);
  else
    result = 0;
  *(_BYTE *)(a1 + 16) = result;
  *(_WORD *)(a1 + 22) = (unsigned __int8)result + 4;
  *(_WORD *)(a1 + 20) = __rev16(a3);
  return result;
}
