// _ssh_cipher_key_len @ 0x1003fe908
__int64 __fastcall ssh_cipher_key_len(unsigned int a1)
{
  if ( a1 > 0xD )
    return 0;
  else
    return qword_10065AD18[a1];
}
