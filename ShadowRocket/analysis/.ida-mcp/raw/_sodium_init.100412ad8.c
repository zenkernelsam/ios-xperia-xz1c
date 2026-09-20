// _sodium_init @ 0x100412ad8
__int64 __fastcall sodium_init(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v8; // x0
  __int64 v9; // x19
  __int64 cpu_features; // x0
  __int64 v11; // x0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  __int64 v16; // x0
  timespec v18; // [xsp+0h] [xbp-10h]

  v8 = sodium_crit_enter(a1, a2, a3, a4, a5, a6, a7, a8, v18);
  v9 = 1;
  if ( !dword_1008044C0 )
  {
    cpu_features = _sodium_runtime_get_cpu_features(v8);
    v11 = randombytes_stir(cpu_features);
    _sodium_alloc_init(v11);
    v12 = _crypto_pwhash_argon2_pick_best_implementation();
    v13 = _crypto_generichash_blake2b_pick_best_implementation(v12);
    v14 = _crypto_onetimeauth_poly1305_pick_best_implementation(v13);
    v15 = _crypto_scalarmult_curve25519_pick_best_implementation(v14);
    v16 = _crypto_stream_chacha20_pick_best_implementation(v15);
    _crypto_stream_salsa20_pick_best_implementation(v16);
    _crypto_aead_aegis128l_pick_best_implementation();
    _crypto_aead_aegis256_pick_best_implementation();
    dword_1008044C0 = 1;
    v9 = 0;
  }
  atomic_store(0, dword_1008044C4);
  return v9;
}
