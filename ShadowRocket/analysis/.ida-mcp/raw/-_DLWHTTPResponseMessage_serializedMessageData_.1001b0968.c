// -[DLWHTTPResponseMessage serializedMessageData] @ 0x1001b0968
id __cdecl -[DLWHTTPResponseMessage serializedMessageData](DLWHTTPResponseMessage *self, SEL a2)
{
  return -[DLWScriptHTTPMessage serializedHTTPData:](self, "serializedHTTPData:", 0);
}
