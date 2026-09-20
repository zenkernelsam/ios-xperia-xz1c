// +[DLWPermissions isRequested:] @ 0x10012bc54
bool __cdecl +[DLWPermissions isRequested:](id a1, SEL a2, signed __int64 a3)
{
  if ( ((unsigned int)objc_msgSend(a1, "isAllowed:") & 1) != 0 )
    return 1;
  else
    return (unsigned __int8)objc_msgSend(a1, "isDenied:", a3);
}
