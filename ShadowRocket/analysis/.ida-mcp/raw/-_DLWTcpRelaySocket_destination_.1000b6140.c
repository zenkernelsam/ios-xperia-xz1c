// -[DLWTcpRelaySocket destination] @ 0x1000b6140
id __cdecl -[DLWTcpRelaySocket destination](DLWTcpRelaySocket *self, SEL a2)
{
  DLWServer *v3; // x21
  id v4; // x22
  DLWServer *v5; // x19
  NSString *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v3, "finalHost"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@:%hu"),
           v4,
           -[DLWServer finalPort](v5, "finalPort")));
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
