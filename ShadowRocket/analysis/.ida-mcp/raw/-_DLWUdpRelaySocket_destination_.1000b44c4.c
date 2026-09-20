// -[DLWUdpRelaySocket destination] @ 0x1000b44c4
id __cdecl -[DLWUdpRelaySocket destination](DLWUdpRelaySocket *self, SEL a2)
{
  DLWUdpSocket *v3; // x21
  NSString *v4; // x22
  DLWUdpSocket *v5; // x19
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket host](v3, "host"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@:%hu"),
           v4,
           -[DLWUdpSocket port](v5, "port")));
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
