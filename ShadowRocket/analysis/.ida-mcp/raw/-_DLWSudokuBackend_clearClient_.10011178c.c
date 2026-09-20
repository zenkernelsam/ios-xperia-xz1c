// -[DLWSudokuBackend clearClient] @ 0x10011178c size=0x40
void __cdecl -[DLWSudokuBackend clearClient](DLWSudokuBackend *self, SEL a2)
{
  wa_sudoku_client_s *client; // x0

  client = self->_client;
  if ( client )
  {
    wa_sudoku_client_free(client);
    self->_client = 0;
  }
  self->_settings = 0;
}