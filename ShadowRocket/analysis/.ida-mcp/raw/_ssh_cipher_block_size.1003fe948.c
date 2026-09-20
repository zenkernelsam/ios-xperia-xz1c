// _ssh_cipher_block_size @ 0x1003fe948
__int64 __fastcall ssh_cipher_block_size(unsigned int a1)
{
  if ( a1 > 0xD )
    return 0;
  else
    return qword_10065ADF8[a1];
}
