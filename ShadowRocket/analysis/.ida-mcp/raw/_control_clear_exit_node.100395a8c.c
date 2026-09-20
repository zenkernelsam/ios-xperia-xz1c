// _control_clear_exit_node @ 0x100395a8c
bool __fastcall control_clear_exit_node(__int64 a1)
{
  if ( a1 )
  {
    *(_BYTE *)(a1 + 128043) = 0;
    *(_BYTE *)(a1 + 128107) = 0;
    if ( *(_DWORD *)(a1 + 40) == 3 )
      *(_BYTE *)(a1 + 128041) = 1;
  }
  return a1 != 0;
}
