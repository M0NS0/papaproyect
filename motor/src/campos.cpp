// Demiurgo · campos.cpp — lo que no se ve: gravedad, aire, calor y luz.
#include "motor.h"

namespace demiurgo {

constexpr float VUELTA_A_256 = 40.7436654f;  // radianes -> 0..256

void Motor::calculaGravedad() {
  gLenta = (u8)(gFuerza < 1 ? 250 * (1 - gFuerza) : 0);
  gExtra = (u8)(gFuerza > 1 ? (gFuerza - 1) * 2 + 0.5f : 0);
  gAngulo = gDicho + gGiro;
  gAngulo -= suelo(gAngulo * (1.0f / 256)) * 256;
  for (int by = 0; by < nby; by++)
    for (int bx = 0; bx < nbx; bx++) {
      float a = gAngulo;
      if (modoG == G_CENTRO || modoG == G_FUERA) {
        float dx = gcx - (bx * LADO + 4), dy = gcy - (by * LADO + 4);
        a = arcotan2(dy, dx) * VUELTA_A_256;
        if (modoG == G_FUERA) a += 128;
      } else if (modoG == G_CERO) {
        a = 64;
      }
      gAng[by * nbx + bx] = (u8)((int)(a + 512.5f) & 255);
    }
}

// La placa se ha girado: todo el universo cae hacia el nuevo suelo. Tumbada en una
// mesa no hay un "abajo" claro y se queda con el último.
void Motor::inclina(float gx, float gy) {
  const float m2 = gx * gx + gy * gy;
  if (!(m2 > 0.12f && m2 < 1e6f)) return;
  float d = arcotan2(gy, gx) * VUELTA_A_256 - 64;
  if (d < -128) d += 256;
  if (absf(d) < 5) d = 0;  // casi de pie: de pie del todo
  float dif = absf(d - gGiro);
  if (dif > 128) dif = 256 - dif;
  if (dif < 1.5f && !(d == 0 && gGiro != 0)) return;
  gGiro = d;
  calculaGravedad();
}

// ---------------------------------------------------------------- aire
// Fluido incompresible en una rejilla gruesa (fuerzas → advección → proyección).
// El calor lo hace subir, la roca lo frena y las fórmulas de la IA lo empujan.
void Motor::pasoAire() {
  // Fuerza escrita por la IA: una fórmula evaluada en cada bloque de aire.
  if (hayFuerza && (nTick & 1)) {
    Entorno e = entorno();
    for (int j = 0; j < nfy; j++)
      for (int i = 0; i < nfx; i++) {
        entornoEn(e, (i + 0.5f) * LADO_F, (j + 0.5f) * LADO_F);
        const int c = j * nfx + i;
        fx[c] = entre(fuerzaX.evalua(e), -4.0f, 4.0f);
        fy[c] = entre(fuerzaY.evalua(e), -4.0f, 4.0f);
      }
  }

  float mayorU = 0;
  bool caliente = false;
  for (int j = 0; j < nfy; j++) {
    const int b0 = j * 2, b1 = menor(b0 + 1, nby - 1);
    for (int i = 0; i < nfx; i++) {
      const int a0 = i * 2, a1 = menor(a0 + 1, nbx - 1), c = j * nfx + i;
      const float q = (T[b0 * nbx + a0] + T[b0 * nbx + a1] + T[b1 * nbx + a0] + T[b1 * nbx + a1]) * 0.25f - tAmb;
      if (modoG != G_CERO && absf(q) > 4) {  // el aire caliente huye de la gravedad
        const float v = gAng[b0 * nbx + a0] * (1.0f / 256.0f), k = entre(q, -80.0f, 700.0f) * 0.00036f * gFuerza;
        ux[c] -= senoVueltas(v + 0.25f) * k;
        uy[c] -= senoVueltas(v) * k;
        caliente = true;
      }
      if (hayFuerza) {
        ux[c] += fx[c] * 0.07f;
        uy[c] += fy[c] * 0.07f;
      }
      const int op = (opaco[b0 * nbx + a0] + opaco[b0 * nbx + a1] + opaco[b1 * nbx + a0] + opaco[b1 * nbx + a1]) >> 2;
      const float roce = op > 150 ? 0.0f : op > 40 ? 0.86f : 0.985f;
      ux[c] = entre(ux[c] * roce, -5.0f, 5.0f);
      uy[c] = entre(uy[c] * roce, -5.0f, 5.0f);
      mayorU = mayor(mayorU, mayor(absf(ux[c]), absf(uy[c])));
    }
  }
  if (!caliente && !hayFuerza && mayorU < 0.02f) {  // aire en calma: nada que calcular
    if (aireVivo) {
      pon(vMag, 0, nb);
      pon(ux, 0, nf * 4);
      pon(uy, 0, nf * 4);
      pon(pres, 0, nf * 4);
      aireVivo = false;
    }
    return;
  }
  aireVivo = true;

  // Advección: cada bloque toma la velocidad del sitio de donde viene su aire.
  for (int j = 0; j < nfy; j++)
    for (int i = 0; i < nfx; i++) {
      const int c = j * nfx + i;
      const float px = entre(i - ux[c] * (1.0f / LADO_F), 0.0f, nfx - 1.001f);
      const float py = entre(j - uy[c] * (1.0f / LADO_F), 0.0f, nfy - 1.001f);
      const int ix = (int)px, iy = (int)py, jx = menor(ix + 1, nfx - 1), jy = menor(iy + 1, nfy - 1);
      const float qx = px - ix, qy = py - iy;
      const int A = iy * nfx + ix, B = iy * nfx + jx, C = jy * nfx + ix, D = jy * nfx + jx;
      const float ka = (1 - qx) * (1 - qy), kb = qx * (1 - qy), kc = (1 - qx) * qy, kd = qx * qy;
      aux[c] = ux[A] * ka + ux[B] * kb + ux[C] * kc + ux[D] * kd;
      auy[c] = uy[A] * ka + uy[B] * kb + uy[C] * kc + uy[D] * kd;
    }
  float* q = ux;
  ux = aux;
  aux = q;
  q = uy;
  uy = auy;
  auy = q;

  // Proyección: quita lo que comprime el aire; de ahí salen los remolinos.
  const bool abierto = borde != CERRADO;
  for (int j = 0; j < nfy; j++)
    for (int i = 0; i < nfx; i++) {
      const int c = j * nfx + i;
      const float l = i ? ux[c - 1] : (abierto ? ux[c] : -ux[c]), r = i < nfx - 1 ? ux[c + 1] : (abierto ? ux[c] : -ux[c]);
      const float u = j ? uy[c - nfx] : (abierto ? uy[c] : -uy[c]), d = j < nfy - 1 ? uy[c + nfx] : (abierto ? uy[c] : -uy[c]);
      aux[c] = 0.5f * (r - l + d - u);
    }
  for (int n = 0; n < 7; n++)
    for (int j = 0; j < nfy; j++)
      for (int i = 0; i < nfx; i++) {
        const int c = j * nfx + i;
        const float fuera = abierto ? 0.0f : pres[c];
        const float l = i ? pres[c - 1] : fuera, r = i < nfx - 1 ? pres[c + 1] : fuera;
        const float u = j ? pres[c - nfx] : fuera, d = j < nfy - 1 ? pres[c + nfx] : fuera;
        pres[c] = (l + r + u + d - aux[c]) * 0.25f;
      }
  for (int j = 0; j < nfy; j++)
    for (int i = 0; i < nfx; i++) {
      const int c = j * nfx + i;
      const float fuera = abierto ? 0.0f : pres[c];
      const float l = i ? pres[c - 1] : fuera, r = i < nfx - 1 ? pres[c + 1] : fuera;
      const float u = j ? pres[c - nfx] : fuera, d = j < nfy - 1 ? pres[c + nfx] : fuera;
      ux[c] -= 0.5f * (r - l);
      uy[c] -= 0.5f * (d - u);
    }

  // Viento que nota cada bloque de materia: el aire más el empujón directo.
  for (int by = 0; by < nby; by++) {
    const float py = entre(by * 0.5f - 0.25f, 0.0f, nfy - 1.001f);
    const int iy = (int)py, jy = menor(iy + 1, nfy - 1);
    const float qy = py - iy;
    for (int bx = 0; bx < nbx; bx++) {
      const float px = entre(bx * 0.5f - 0.25f, 0.0f, nfx - 1.001f);
      const int ix = (int)px, jx = menor(ix + 1, nfx - 1);
      const float qx = px - ix;
      const int A = iy * nfx + ix, B = iy * nfx + jx, C = jy * nfx + ix, D = jy * nfx + jx;
      const float ka = (1 - qx) * (1 - qy), kb = qx * (1 - qy), kc = (1 - qx) * qy, kd = qx * qy;
      float vx = ux[A] * ka + ux[B] * kb + ux[C] * kc + ux[D] * kd;
      float vy = uy[A] * ka + uy[B] * kb + uy[C] * kc + uy[D] * kd;
      if (hayFuerza) {
        vx += (fx[A] * ka + fx[B] * kb + fx[C] * kc + fx[D] * kd) * 1.2f;
        vy += (fy[A] * ka + fy[B] * kb + fy[C] * kc + fy[D] * kd) * 1.2f;
      }
      const float m = raiz(vx * vx + vy * vy) * 32.0f;
      const int b = by * nbx + bx;
      vMag[b] = (u8)menor(m, 255.0f);
      if (m >= 1) vAng[b] = (u8)((int)(arcotan2(vy, vx) * VUELTA_A_256 + 512.5f) & 255);
    }
  }
}

void Motor::vientoEn(float x, float y, float& vx, float& vy) const {
  const int c = entre((int)y / LADO_F, 0, nfy - 1) * nfx + entre((int)x / LADO_F, 0, nfx - 1);
  vx = ux[c];
  vy = uy[c];
  if (hayFuerza) {
    vx += fx[c] * 1.2f;
    vy += fy[c] * 1.2f;
  }
}

// ---------------------------------------------------------------- calor
void Motor::pasoCalor() {
  const bool alReves = nTick & 1;
  for (int n = 0; n < nb; n++) {
    const int b = alReves ? nb - 1 - n : n;
    const int bx = b % nbx, by = b / nbx;
    float q = T[b];
    const float macizo = opaco[b] * (1.0f / 255);  // la roca pierde y conduce peor el calor que el aire
    q += (tAmb - q) * (0.012f - 0.008f * macizo);
    const float l = bx ? T[b - 1] : q, r = bx < nbx - 1 ? T[b + 1] : q;
    const float u = by ? T[b - nbx] : q, d = by < nby - 1 ? T[b + nbx] : q;
    q += ((l + r + u + d) * 0.25f - q) * (0.14f - 0.10f * macizo);
    if (vMag[b] > 4) {  // el viento arrastra el calor
      const int k = ((vAng[b] + 32) >> 6) & 3;  // 0=E 1=S 2=O 3=N
      const float desde = k == 0 ? l : k == 1 ? u : k == 2 ? r : d;
      q += (desde - q) * menor(0.45f, vMag[b] * (1.0f / 320.0f));
    }
    T[b] = entre(q, -273.0f, 4000.0f);
  }
}

// ---------------------------------------------------------------- luz
// Cada bloque emite la luz de sus átomos; se difunde con filtros recursivos que
// se frenan en lo opaco. Dos pasadas en cruz dan un halo redondo por muy poco.
void Motor::pasoLuz() {
  const int fl[3] = {(int)(destello[0] * 128), (int)(destello[1] * 128), (int)(destello[2] * 128)};
  if (!(fl[0] | fl[1] | fl[2])) {  // a oscuras no hay nada que difundir
    bool algo = false;
    for (int k = 0; k < nb * 3 && !algo; k++) algo = ac[k] | luz[k];
    if (!algo) return;
  }
  for (int pasada = 0; pasada < 2; pasada++) {
    for (int c = 0; c < 3; c++) {
      for (int by = 0; by < nby; by++) {
        u16* f = ac + by * nbx * 3 + c;
        const u8* o = opaco + by * nbx;
        u32 v = 0;
        for (int bx = 0; bx < nbx; bx++) {
          const u32 k = 172 - (o[bx] * 120u >> 8);
          v = (v * k + f[bx * 3] * (256 - k)) >> 8;
          f[bx * 3] = (u16)v;
        }
        v = 0;
        for (int bx = nbx - 1; bx >= 0; bx--) {
          const u32 k = 172 - (o[bx] * 120u >> 8);
          v = (v * k + f[bx * 3] * (256 - k)) >> 8;
          f[bx * 3] = (u16)v;
        }
      }
      for (int bx = 0; bx < nbx; bx++) {
        u16* f = ac + bx * 3 + c;
        const u8* o = opaco + bx;
        const int z = nbx * 3;
        u32 v = 0;
        for (int by = 0; by < nby; by++) {
          const u32 k = 172 - (o[by * nbx] * 120u >> 8);
          v = (v * k + f[by * z] * (256 - k)) >> 8;
          f[by * z] = (u16)v;
        }
        v = 0;
        for (int by = nby - 1; by >= 0; by--) {
          const u32 k = 172 - (o[by * nbx] * 120u >> 8);
          v = (v * k + f[by * z] * (256 - k)) >> 8;
          f[by * z] = (u16)v;
        }
      }
    }
  }
  for (int b = 0; b < nb; b++) {
    u16* a = ac + b * 3;
    u8* l = luz + b * 3;
    // Curva suave: una chispa ya se nota y un mar de lava no quema la imagen. El freno
    // es el mismo para los tres colores, así que la luz no se vuelve gris.
    const u32 k = (235u << 8) / (mayor(mayor(a[0], a[1]), a[2]) + 900u);
    for (int c = 0; c < 3; c++) {
      const int meta = (int)(a[c] * k >> 8) + fl[c];
      l[c] = (u8)menor(255, (l[c] * 3 + meta + (meta > l[c] ? 3 : 0)) >> 2);
      a[c] = 0;
    }
  }
}

// Luz del cielo: entra por el lado contrario a la gravedad y se apaga dentro de
// la materia. Da el claroscuro de las cuevas y el azul oscuro del fondo del mar.
void Motor::pasoCielo() {
  if (modoG == G_CERO || modoG == G_FUERA) {
    pon(cieloA, 255, nb);
    return;
  }
  int arr = 255, aba = 255, izq = 255, der = 255;
  if (modoG == G_UNIFORME) {
    const float sy = senoVueltas(gAngulo / 256), sx = senoVueltas(gAngulo / 256 + 0.25f);
    arr = sy > 0.3f ? 255 : 0;
    aba = sy < -0.3f ? 255 : 0;
    izq = sx > 0.3f ? 255 : 0;
    der = sx < -0.3f ? 255 : 0;
  }
  // Al cuadrado: la roca corta la luz enseguida y el agua la deja llegar al fondo.
  auto pasaLuz = [&](int b, int v) { return v * (256 - (opaco[b] * opaco[b] * 150 >> 16)) >> 8; };
  for (int by = 0; by < nby; by++)
    for (int bx = 0; bx < nbx; bx++) {
      const int b = by * nbx + bx;
      const int u = by ? cieloA[b - nbx] : arr, l = bx ? cieloA[b - 1] * 246 >> 8 : izq;
      const int ul = by && bx ? cieloA[b - nbx - 1] * 250 >> 8 : 0, ur = by && bx < nbx - 1 ? cieloA[b - nbx + 1] * 250 >> 8 : 0;
      cieloA[b] = (u8)pasaLuz(b, mayor(mayor(u, l), mayor(ul, ur)));
    }
  for (int by = nby - 1; by >= 0; by--)
    for (int bx = nbx - 1; bx >= 0; bx--) {
      const int b = by * nbx + bx;
      const int d = by < nby - 1 ? cieloA[b + nbx] * 246 >> 8 : aba, r = bx < nbx - 1 ? cieloA[b + 1] * 246 >> 8 : der;
      const int dr = by < nby - 1 && bx < nbx - 1 ? cieloA[b + nbx + 1] * 244 >> 8 : 0;
      const int dl = by < nby - 1 && bx ? cieloA[b + nbx - 1] * 244 >> 8 : 0;
      cieloA[b] = (u8)mayor((int)cieloA[b], pasaLuz(b, mayor(mayor(d, r), mayor(dl, dr))));
    }
}

}  // namespace demiurgo
