// _ssh_cipher_iv_len @ 0x1003fe928
__int64 __fastcall ssh_cipher_iv_len(unsigned int a1)
{
  if ( a1 > 0xD )
    return 0;
  else
    return qword_10065AD88[a1];
}
