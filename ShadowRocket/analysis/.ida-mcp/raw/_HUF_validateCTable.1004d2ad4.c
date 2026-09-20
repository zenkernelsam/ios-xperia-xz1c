// _HUF_validateCTable @ 0x1004d2ad4
bool __fastcall HUF_validateCTable(__int64 a1, int *a2, unsigned int a3)
{
  int v4; // w8
  unsigned __int8 *v5; // x9
  __int64 v6; // x10
  int v7; // t1
  int v8; // w11
  int v9; // t1
  bool v10; // zf
  int v11; // w11

  if ( *(unsigned __int8 *)(a1 + 1) < a3 )
    return 0;
  v4 = 0;
  v5 = (unsigned __int8 *)(a1 + 8);
  v6 = a3 + 1;
  do
  {
    v7 = *a2++;
    v10 = v7 == 0;
    v9 = *v5;
    v5 += 8;
    v8 = v9;
    v10 = !v10 && v8 == 0;
    v11 = v10;
    v4 |= v11;
    --v6;
  }
  while ( v6 );
  return v4 == 0;
}
