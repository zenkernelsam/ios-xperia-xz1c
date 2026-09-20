// -[DLWSudokuBackend backendHasFailed] @ 0x100111fe8 size=0x48
bool __cdecl -[DLWSudokuBackend backendHasFailed](DLWSudokuBackend *self, SEL a2)
{
  wa_sudoku_client_s *client; // x0

  if ( ((unsigned int)-[DLWSudokuBackend sudokuState](self, "sudokuState") & 0x10) != 0 )
  {
    LOBYTE(client) = 1;
  }
  else
  {
    client = self->_client;
    if ( client )
      LOBYTE(client) = wa_sudoku_client_has_failed((__int64)client);
  }
  return (char)client;
}