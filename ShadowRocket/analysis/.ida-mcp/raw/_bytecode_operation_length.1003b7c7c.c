// _bytecode_operation_length @ 0x1003b7c7c
__int64 __fastcall bytecode_operation_length(unsigned __int16 *a1)
{
  __int64 v2; // x9
  char *v3; // x10
  __int64 result; // x0

  v2 = *a1;
  v3 = (char *)&unk_10072F030 + 32 * v2;
  if ( (unsigned int)v2 >= 0x2B )
    v3 = (char *)&unk_10072F590;
  result = *((unsigned int *)v3 + 5);
  if ( ((unsigned int)v2 | 2) == 0x1E )
    return (unsigned int)result + 2 * a1[1];
  return result;
}
