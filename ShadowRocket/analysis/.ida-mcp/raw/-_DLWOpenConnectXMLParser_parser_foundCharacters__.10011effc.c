// -[DLWOpenConnectXMLParser parser:foundCharacters:] @ 0x10011effc
void __cdecl -[DLWOpenConnectXMLParser parser:foundCharacters:](DLWOpenConnectXMLParser *self, SEL a2, id a3, id a4)
{
  -[NSMutableString appendString:](self->_currentText, "appendString:", a4);
}
