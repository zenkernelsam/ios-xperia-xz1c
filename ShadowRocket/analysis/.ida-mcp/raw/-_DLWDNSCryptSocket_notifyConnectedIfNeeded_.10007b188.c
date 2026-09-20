// -[DLWDNSCryptSocket notifyConnectedIfNeeded] @ 0x10007b188 size=0xcc
void __cdecl -[DLWDNSCryptSocket notifyConnectedIfNeeded](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDNSSocketDelegate *v3; // x20
  DLWDNSServer *v4; // x21

  -[DLWDNSCryptSocket setUpgraded:](self, "setUpgraded:", 0);
  -[DLWDNSBaseSocket setFailed:](self, "setFailed:", 0);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
  if ( !-[DLWDNSCryptSocket didNotifyConnected](self, "didNotifyConnected") )
  {
    -[DLWDNSCryptSocket setDidNotifyConnected:](self, "setDidNotifyConnected:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    if ( (objc_opt_respondsToSelector(v3, "dnsSocket:didConnectToServer:") & 1) != 0 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      -[DLWDNSSocketDelegate dnsSocket:didConnectToServer:](v3, "dnsSocket:didConnectToServer:", self, v4);
      objc_release(v4);
    }
    objc_release(v3);
  }
}