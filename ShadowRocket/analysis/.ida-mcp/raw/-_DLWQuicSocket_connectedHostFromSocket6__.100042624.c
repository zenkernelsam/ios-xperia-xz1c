// -[DLWQuicSocket connectedHostFromSocket6:] @ 0x100042624
id __cdecl -[DLWQuicSocket connectedHostFromSocket6:](DLWQuicSocket *self, SEL a2, int a3)
{
  socklen_t v5; // [xsp+0h] [xbp-30h] BYREF
  sockaddr v6; // [xsp+4h] [xbp-2Ch] BYREF

  v5 = 28;
  if ( getpeername(a3, &v6, &v5) < 0 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "hostFromSockaddr6:", &v6)));
}
