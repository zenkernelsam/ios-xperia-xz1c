// _llhttp_should_keep_alive @ 0x10041984c
bool __fastcall llhttp_should_keep_alive(__int64 a1)
{
  if ( *(_BYTE *)(a1 + 74) && *(_BYTE *)(a1 + 75) )
  {
    if ( (*(_WORD *)(a1 + 82) & 2) != 0 )
      return 0;
  }
  else if ( (*(_WORD *)(a1 + 82) & 1) == 0 )
  {
    return 0;
  }
  return !llhttp_message_needs_eof(a1);
}
