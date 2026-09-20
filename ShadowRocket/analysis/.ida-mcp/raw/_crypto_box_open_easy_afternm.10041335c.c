// _crypto_box_open_easy_afternm @ 0x10041335c
__int64 __fastcall crypto_box_open_easy_afternm(__int64 a1, __int64 a2, unsigned __int64 a3, __int64 a4, __int64 a5)
{
  if ( a3 >= 0x10 )
    return crypto_secretbox_open_detached(a1, a2 + 16, a2, a3 - 16, a4, a5);
  else
    return 0xFFFFFFFFLL;
}
