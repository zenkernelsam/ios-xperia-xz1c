// _fe25519_invert @ 0x100413a98
__int64 __fastcall fe25519_invert(__int64 a1, __int64 a2)
{
  int v4; // w20
  int v5; // w20
  int v6; // w20
  int v7; // w20
  int v8; // w20
  int v9; // w20
  int v10; // w20
  int v11; // w20
  _BYTE v13[40]; // [xsp+8h] [xbp-B8h] BYREF
  _BYTE v14[40]; // [xsp+30h] [xbp-90h] BYREF
  _BYTE v15[40]; // [xsp+58h] [xbp-68h] BYREF
  _BYTE v16[40]; // [xsp+80h] [xbp-40h] BYREF

  sub_100413CC4(v16);
  sub_100413CC4(v15);
  sub_100413CC4(v15);
  sub_100413E38(v15, a2, v15);
  sub_100413E38(v16, v16, v15);
  sub_100413CC4(v14);
  sub_100413E38(v15, v15, v14);
  sub_100413CC4(v14);
  v4 = 4;
  do
  {
    sub_100413CC4(v14);
    --v4;
  }
  while ( v4 );
  sub_100413E38(v15, v14, v15);
  sub_100413CC4(v14);
  v5 = 9;
  do
  {
    sub_100413CC4(v14);
    --v5;
  }
  while ( v5 );
  sub_100413E38(v14, v14, v15);
  sub_100413CC4(v13);
  v6 = 19;
  do
  {
    sub_100413CC4(v13);
    --v6;
  }
  while ( v6 );
  sub_100413E38(v14, v13, v14);
  v7 = 10;
  do
  {
    sub_100413CC4(v14);
    --v7;
  }
  while ( v7 );
  sub_100413E38(v15, v14, v15);
  sub_100413CC4(v14);
  v8 = 49;
  do
  {
    sub_100413CC4(v14);
    --v8;
  }
  while ( v8 );
  sub_100413E38(v14, v14, v15);
  sub_100413CC4(v13);
  v9 = 99;
  do
  {
    sub_100413CC4(v13);
    --v9;
  }
  while ( v9 );
  sub_100413E38(v14, v13, v14);
  v10 = 50;
  do
  {
    sub_100413CC4(v14);
    --v10;
  }
  while ( v10 );
  sub_100413E38(v15, v14, v15);
  v11 = 5;
  do
  {
    sub_100413CC4(v15);
    --v11;
  }
  while ( v11 );
  return sub_100413E38(a1, v15, v16);
}
