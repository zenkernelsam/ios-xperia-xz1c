// -[DLWHTTPRequestMessage serializedMessageData] @ 0x1001b02b4
id __cdecl -[DLWHTTPRequestMessage serializedMessageData](DLWHTTPRequestMessage *self, SEL a2)
{
  return -[DLWScriptHTTPMessage serializedHTTPData:](
           self,
           "serializedHTTPData:",
           (unsigned int)-[DLWScriptHTTPMessage hasEarlyResponse](self, "hasEarlyResponse") ^ 1);
}
