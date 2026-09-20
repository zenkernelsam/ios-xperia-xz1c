// -[DLWL3PacketRelaySocket close] @ 0x1000b33fc size=0x2c
void __cdecl -[DLWL3PacketRelaySocket close](DLWL3PacketRelaySocket *self, SEL a2)
{
  -[DLWRelaySocket setClosed:](self, "setClosed:", 1);
  -[DLWRelaySocket setDelegate:](self, "setDelegate:", 0);
}