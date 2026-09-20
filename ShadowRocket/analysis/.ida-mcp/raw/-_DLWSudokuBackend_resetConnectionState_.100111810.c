// -[DLWSudokuBackend resetConnectionState] @ 0x100111810 size=0x94
void __cdecl -[DLWSudokuBackend resetConnectionState](DLWSudokuBackend *self, SEL a2)
{
  -[DLWSudokuBackend clearClient](self, "clearClient");
  -[DLWSudokuBackend setSudokuState:](self, "setSudokuState:", 0);
  -[DLWSudokuBackend setCachedTargetAddress:](self, "setCachedTargetAddress:", 0);
  -[DLWSudokuBackend setHttpResponseIncoming:](self, "setHttpResponseIncoming:", 0);
  -[DLWSudokuBackend setHttpPayloadIncoming:](self, "setHttpPayloadIncoming:", 0);
  -[DLWSudokuBackend setWebSocketKey:](self, "setWebSocketKey:", 0);
  -[DLWSudokuBackend setHttpRequestSent:](self, "setHttpRequestSent:", 0);
  -[DLWSudokuBackend setHttpTransportReady:](self, "setHttpTransportReady:", 0);
  -[DLWSudokuBackend setUotIncoming:](self, "setUotIncoming:", 0);
  -[DLWSudokuBackend setUotPackets:](self, "setUotPackets:", 0);
  -[DLWSudokuBackend setUotPacketIndex:](self, "setUotPacketIndex:", 0);
}