# WS-08 implementation and verification

Section 2.1 through 2.6 is complete. No commit, push, C++ change or rebuild. All 485 workspace tests passed normally and guarded. All 48 protected files matched. Workspace lint returned four existing advisories in formats, host and image. The movie package returned zero findings.

## Scalar release throughput

The benchmark reported -O3. After one warmup, each median covers five runs of 60 pictures at 640×480 with sound, conversion and checksums.

| Codec | Median seconds | Frames per second |
|---|---:|---:|
| BIKi | 0.382590053 | 156.83 |
| Interplay | 0.255616203 | 234.73 |

## Scope and evidence

The lookup uses ResType.Mve.format() for the design’s Format.Mve because WS-05 exposes Format as a struct. The signature tail follows the PST bytes 33 11 as specified in the E2E handoff. The approved D810 through D817 are recorded in blood/AGENTS.md and migration/blood/ws-08-movies.md. T548 confirmed D814, D816 and the skipped copy and lookahead aspects of D817 in the preceding E2E phase. D810 through D813, D815 and relative Bink wake timing were read only on the C++ side. I did not repeat the C++ run. AVFrame::get_buffer uses visible luma dimensions while the C++ decoder writes whole blocks, a potential overrun on unaligned dimensions identified by source inspection. Blood pads reference planes per design.

Coverage is synthetic apart from the truncated PST override. No long game movie, physical output device, non-aligned Bink clip, or exhaustive variation of Huffman trees, transform coefficients, sample rates and Interplay split patterns was tested. Review and user verification remain separate.

## Files changed by this worker

- `blood/movie/movie.blood`
- `blood/movie/package.blood`
- `blood/movie/bink.blood`
- `blood/movie/bink_audio.blood`
- `blood/movie/bundles.blood`
- `blood/movie/fft.blood`
- `blood/movie/mve.blood`
- `blood/movie/mve_audio.blood`
- `blood/movie/mve_video.blood`
- `blood/movie/picture.blood`
- `blood/movie/playback.blood`
- `blood/movie/tables.blood`
- `blood/movie/transform.blood`
- `blood/AGENTS.md`
- `migration/blood/ws-08-movies.md`
- `openspec/changes/ws-08-movies/tasks.md`

## Exact command output

### `blood check` (exit 0)

```text
ok: check
```

### `blood lint` (exit 0)

```text
gemrb.formats.Item.normalize: advice lint[bool_param_flag] (gemrb.formats.Item.normalize): public function `gemrb.formats.Item.normalize` takes 2 `bool` parameters (bare `fn` without `priv` is public API); multiple boolean flags are easy to transpose at call sites | fix: mark an internal helper `priv fn`, or group the flags into a named struct or an enum that makes invalid combinations unrepresentable
gemrb.formats.Spell.normalize: advice lint[bool_param_flag] (gemrb.formats.Spell.normalize): public function `gemrb.formats.Spell.normalize` takes 2 `bool` parameters (bare `fn` without `priv` is public API); multiple boolean flags are easy to transpose at call sites | fix: mark an internal helper `priv fn`, or group the flags into a named struct or an enum that makes invalid combinations unrepresentable
gemrb.host.Window.open: advice lint[bool_param_flag] (gemrb.host.Window.open): public function `gemrb.host.Window.open` takes 2 `bool` parameters (bare `fn` without `priv` is public API); multiple boolean flags are easy to transpose at call sites | fix: mark an internal helper `priv fn`, or group the flags into a named struct or an enum that makes invalid combinations unrepresentable
gemrb.image.Animation.mirror: advice lint[bool_param_flag] (gemrb.image.Animation.mirror): public function `gemrb.image.Animation.mirror` takes 2 `bool` parameters (bare `fn` without `priv` is public API); multiple boolean flags are easy to transpose at call sites | fix: mark an internal helper `priv fn`, or group the flags into a named struct or an enum that makes invalid combinations unrepresentable
```

### `blood test` (exit 0)

```text
ok listed=0 picked=485 executed=485 passed=485 failed=0 skipped=0 refused=0
```

### `blood test --guard` (exit 0)

```text
ok listed=0 picked=485 executed=485 passed=485 failed=0 skipped=0 refused=0
```

### `blood bench -k movie` (exit 0)

```text
name    median ns/iter  p95 ns/iter  peak RSS
---------------------------------------------
benchb       382590053    389712729   9.2 MiB
benchm       255616203    259970098   8.2 MiB
bench: 2 benchmarks (-O3)
```

### `sha256sum -c .e2e-first/ws-08-movies/tests.sha256` (exit 0)

```text
blood/e2e/MovieVectors.h: OK
blood/e2e/Vectors.cpp: OK
blood/e2e/vectors_e2e.py: OK
blood/movie/inputs_tests.blood: OK
blood/movie/movie_tests.blood: OK
blood/movie/playback_tests.blood: OK
blood/movie/throughput_tests.blood: OK
gemrb/CMakeLists.txt: OK
gemrb/tests/resources/foundations/movies.txt: OK
gemrb/tests/resources/movies/bars.mve: OK
gemrb/tests/resources/movies/bigm.mve: OK
gemrb/tests/resources/movies/big.mve: OK
gemrb/tests/resources/movies/bikf.mve: OK
gemrb/tests/resources/movies/bundle.mve: OK
gemrb/tests/resources/movies/compressed.mve: OK
gemrb/tests/resources/movies/count.mve: OK
gemrb/tests/resources/movies/dct.mve: OK
gemrb/tests/resources/movies/delta1.mve: OK
gemrb/tests/resources/movies/delta2.mve: OK
gemrb/tests/resources/movies/denom.mve: OK
gemrb/tests/resources/movies/green.mve: OK
gemrb/tests/resources/movies/index.mve: OK
gemrb/tests/resources/movies/luma.mve: OK
gemrb/tests/resources/movies/make.py: OK
gemrb/tests/resources/movies/manifest.txt: OK
gemrb/tests/resources/movies/many.mve: OK
gemrb/tests/resources/movies/map.mve: OK
gemrb/tests/resources/movies/max.mve: OK
gemrb/tests/resources/movies/mono.mve: OK
gemrb/tests/resources/movies/motion.mve: OK
gemrb/tests/resources/movies/mov.mve: OK
gemrb/tests/resources/movies/opcode.mve: OK
gemrb/tests/resources/movies/order.mve: OK
gemrb/tests/resources/movies/outside.mve: OK
gemrb/tests/resources/movies/palette.mve: OK
gemrb/tests/resources/movies/rate.mve: OK
gemrb/tests/resources/movies/rdft.mve: OK
gemrb/tests/resources/movies/rgb.mve: OK
gemrb/tests/resources/movies/segment.mve: OK
gemrb/tests/resources/movies/shortb.mve: OK
gemrb/tests/resources/movies/shortm.mve: OK
gemrb/tests/resources/movies/silent.mve: OK
gemrb/tests/resources/movies/storage.mve: OK
gemrb/tests/resources/movies/timer.mve: OK
gemrb/tests/resources/movies/two.mve: OK
gemrb/tests/resources/movies/wbm.mve: OK
gemrb/tests/resources/movies/zerom.mve: OK
gemrb/tests/resources/movies/zero.mve: OK
```
