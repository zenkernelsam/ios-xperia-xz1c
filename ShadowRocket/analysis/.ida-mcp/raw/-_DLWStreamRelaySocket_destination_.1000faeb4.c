// -[DLWStreamRelaySocket destination] @ 0x1000faeb4
id __cdecl -[DLWStreamRelaySocket destination](DLWStreamRelaySocket *self, SEL a2)
{
  DLWServer *v3; // x20
  DLWServer *v4; // x21
  id v5; // x22
  DLWServer *v6; // x23
  NSString *v7; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v4, "finalHost"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@:%hu"),
             v5,
             -[DLWServer finalPort](v6, "finalPort")));
    objc_release(v6);
    objc_release(v5);
    objc_release(v4);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
  }
  return objc_autoreleaseReturnValue(v7);
}
