// _ssh_session_wants_write @ 0x100401fd8 size=0x38
bool __fastcall ssh_session_wants_write(_BOOL8 result)
{
  if ( result )
    return *(_QWORD *)(result + 198608) < *(_QWORD *)(result + 198616)
        || *(_BYTE *)(result + 198769)
        || *(_QWORD *)(result + 198816) != 0;
  return result;
}