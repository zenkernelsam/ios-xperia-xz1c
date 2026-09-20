// -[DLWQuicSocket connectedHostFromSocket4:] @ 0x100042594
id __cdecl -[DLWQuicSocket connectedHostFromSocket4:](DLWQuicSocket *self, SEL a2, int a3)
{
  socklen_t v5; // [xsp+4h] [xbp-2Ch] BYREF
  sockaddr v6; // [xsp+8h] [xbp-28h] BYREF

  v5 = 16;
  if ( getpeername(a3, &v6, &v5) < 0 )
    return objc_autoreleaseReturnValue(0);
  else
    return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "hostFromSockaddr4:", &v6)));
}
