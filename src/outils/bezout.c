// Entrée : a, b entiers (naturels)
// Sortie : r entier (naturel) et  u, v entiers relatifs tels que r = pgcd(a, b) et r = a*u+b*v
//
// Initialisation : r := a, r' := b, u := 1, v := 0, u' := 0, v' := 1
// 								 q  quotient entier
// 								 rs, us, vs  variables de stockage intermédiaires
//
// les égalités r = a*u+b*v et r' = a*u'+b*v' sont des invariants de boucle
//
// tant que (r' ≠ 0) faire
// 	 q := r÷r'
// 	 rs := r, us := u, vs := v,
// 	 r := r', u := u', v := v',
// 	 r' := rs - q*r', u' = us - q*u', v' = vs - q*v'
// 	fait
// renvoyer (r, u, v)
#include "rsa_common_header.h"
#include "../Phase1/phase1.h"
#include "../Phase2/phase2.h"
#include <inttypes.h>
/// \brief
int64_t bezout(uint64_t a,uint64_t b,int64_t *u,int64_t *v){
/// \pre a, b entier naturels
/// \post r entier (naturel) et  u, v entiers relatifs tels que r = pgcd(a, b) et r = a*u+b*v mod b
/// \param[in] : a, b entiers (naturels)
/// \param[out] : u, v entiers relatifs tels que r = pgcd(a, b) et r = a*u+b*v mod b
/// \returns r entier
 	int64_t r = a;
	int64_t rp = b;
	int64_t up = 0;
	int64_t vp = 1;
	int64_t rs,vs,us,q;
 	*u = 1; *v = 0;
	assert(r == a*(*u)+b*(*v) && rp == a*up+b*vp);// invariant
	while (rp!=0){
    /// \invariant r = a*u+b*v et r' = a*u'+b*v'
    assert(r == a*(*u)+b*(*v) && rp == a*up+b*vp);// invariant
		q = r/rp;
		rs = r; us = *u; vs = *v;
		r = rp; *u = up; *v = vp;
		rp = rs - q*rp; up = us - q*up; vp = vs - q*vp;
	}
	return r;
}

int64_t bezoutRSA(uint64_t a,uint64_t b,int64_t *u,int64_t *v){
  /// \brief récupère (r,u,v) de Bézout. Si u est négatif on le remplace par
  /// \brief le premier qui est supérieur à 2
  /// returns u
  int64_t r = bezout(a,b,u,v);
  fprintf(logfp,"bezoutRSA : r = %" PRId64 " U = %" PRId64 " V = %" PRId64 "\n",r,*u,*v);
  while (*u<=2){
    *u = *u+b;
  }
  return *u;
}

/*Fonctions de Bezout utilisant GMP pour empêcher le dépassement lorsque M et C > INT64_MAX*/

void Bezout_GMP (uint64_t a,uint64_t b,mpz_t u,mpz_t v, mpz_t r) {
    mpz_t rp, up, vp, rs, vs, us, q;
    mpz_inits(rp, up, vp, rs, vs, us, q, NULL);

    mpz_set_ui(r, a);
    mpz_set_ui(rp, b);
    mpz_set_ui(up, 0);
    mpz_set_ui(vp, 1);

	mpz_set_ui(u, 1);
	mpz_set_ui(v, 0);

    mpz_t iv1, iv2;
    mpz_inits(iv1, iv2, NULL);

    mpz_mul_ui(iv1, u, a);
    mpz_addmul_ui(iv1, v, b);
    mpz_mul_ui(iv2, up, a);
    mpz_addmul_ui(iv2, vp, b);

    assert(mpz_cmp(r, iv1) == 0 && mpz_cmp(rp, iv2));// invariant
	while (mpz_cmp_ui(rp, 0) != 0){
        /// \invariant r = a*u+b*v et r' = a*u'+b*v'
        assert(mpz_cmp(r, iv1) == 0 && mpz_cmp(rp, iv2));// invariant

        mpz_tdiv_q(q, r, rp);
        mpz_set(rs, r);
        mpz_set(us, u);
        mpz_set(vs, v);
        mpz_set(r, rp);
        mpz_set(u, up);
        mpz_set(v, vp);

        mpz_mul(rp, q, rp);
        mpz_sub(rp, rs, rp);
        mpz_mul(up, q, up);
        mpz_sub(up, us, up);
        mpz_mul(vp, q, vp);
        mpz_sub(vp, vs, vp);

		mpz_mul_ui(iv1, u, a);
        mpz_addmul_ui(iv1, v, b);
        mpz_mul_ui(iv2, up, a);
        mpz_addmul_ui(iv2, vp, b);
	}

	mpz_clears(rp, up, vp, rs, vs, us, q, iv1, iv2, NULL);
}

void BezoutRSA_GMP(uint64_t a,uint64_t b,mpz_t u,mpz_t v) {
    mpz_t r;
    mpz_init(r);
    Bezout_GMP(a, b, u, v, r);
    gmp_fprintf(logfp,"bezoutRSA : r = %Zd U = %Zd V = %Zd\n",r,u,v);

    while (mpz_cmp_ui(u, 2) <= 0){
        mpz_add_ui(u, u, b);
    }

    mpz_clear(r);

}

