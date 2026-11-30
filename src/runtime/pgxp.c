#include "pgxp.h"
#include <math.h>
#include <limits.h>

#include "psx.h"

bool g_pgxp;
bool g_pgxp_weapon;

static PgxpVtx g_gte[3];          /* SXY0..SXY2 */
static PgxpVtx g_gpr[32];
static PgxpVtx g_ram_sh[0x200000 / 4];
static PgxpVtx g_spad_sh[0x400 / 4];

static inline PgxpVtx *mem_slot(uint32_t a) {
    uint32_t p = a & 0x1FFFFFFFu;
    if (p < 0x00800000u)
        return &g_ram_sh[(p & 0x1FFFFC) >> 2];
    if ((p & 0xFFFFFC00u) == 0x1F800000u)
        return &g_spad_sh[(p & 0x3FC) >> 2];
    return NULL;
}

void pgxp_reset(void) {
    /* Explicit validity preserves points at z=0 until clipping. */
    memset(g_gte, 0, sizeof g_gte);
    memset(g_gpr, 0, sizeof g_gpr);
    memset(g_ram_sh, 0, sizeof g_ram_sh);
    memset(g_spad_sh, 0, sizeof g_spad_sh);
}

void pgxp_gte_push(double x, double y, double w, uint32_t raw, bool valid) {
    g_gte[0] = g_gte[1];
    g_gte[1] = g_gte[2];
    g_gte[2] = (PgxpVtx){.x=x,.y=y,.w=w,.valid=valid && isfinite(x) && isfinite(y) && isfinite(w),.raw=raw,.space=g_pgxp_weapon?2:1};
}

void pgxp_gte_set(int reg, const PgxpVtx *v) {
    if (reg == 15) { /* SXYP pushes the FIFO */
        g_gte[0] = g_gte[1];
        g_gte[1] = g_gte[2];
        g_gte[2] = *v;
    } else if (reg >= 12 && reg <= 14) {
        g_gte[reg - 12] = *v;
    }
}

/* NCLIP (the winding of SXY0..SXY2, used for back-face culling) goes
 * wrong when a vertex is at or behind the camera or far off-screen: the
 * GTE clamps those to the edge of its range, the integer coordinates no
 * longer describe the polygon, and the sign can cull a visible
 * near-camera polygon or keep a back face. The homogeneous positions give
 * the true winding: det[x y w] = w0·w1·w2 × the screen-space value, and
 * its sign stays the orientation of the triangle as seen from the eye
 * when some w <= 0. Only those cases are corrected (keeping the integer
 * magnitude); everything else gets the hardware result. */
static bool analytical_nclip(const uint32_t sxy[3], int32_t *area) {
    for (int i = 0; i < 3; i++)
        if (!g_gte[i].valid || g_gte[i].raw != sxy[i])
            return false;
    const PgxpVtx *a = &g_gte[0], *b = &g_gte[1], *c = &g_gte[2];
    /* Homogeneous winding stays meaningful through z = 0. Subtract one
     * row before the determinant to reduce cancellation. */
    double bx = b->x - a->x, by = b->y - a->y, bz = b->w - a->w;
    double cx = c->x - a->x, cy = c->y - a->y, cz = c->w - a->w;
    double det = a->x * (by * cz - bz * cy) -
                 a->y * (bx * cz - bz * cx) +
                 a->w * (bx * cy - by * cx);
    double scale = fmax(1.0, fabs(a->w)) * fmax(1.0, fabs(b->w)) *
                   fmax(1.0, fabs(c->w));
    double v = det / scale;
    if (!isfinite(v)) return false;
    if (v > INT_MAX) *area = INT_MAX;
    else if (v < -INT_MAX) *area = -INT_MAX;
    else if (v > 0.0) *area = (int32_t)fmax(1.0, v);
    else if (v < 0.0) *area = (int32_t)fmin(-1.0, v);
    else *area = 0;
    return true;
}
int64_t pgxp_nclip(int64_t native,const uint32_t sxy[3]) {
    int32_t area;return analytical_nclip(sxy,&area)?area:native;
}


bool pgxp_lookup(uint32_t addr, uint32_t word, PgxpVtx *out) {
    if (!addr)
        return false;
    PgxpVtx *s = mem_slot(addr);
    if (!s || s->raw != word || !s->valid)
        return false;
    *out = *s;
    return true;
}

/* --- recompiler hooks ------------------------------------------------ */

void pgxp_mfc2(int rt, int rd) {
    if (rt == 0)
        return;
    int i = rd == 15 ? 2 : rd - 12;
    g_gpr[rt] = g_gte[i];
}

void pgxp_mtc2(int rd, int rt) {
    PgxpVtx v = g_gpr[rt];
    if (v.raw != g_cpu->r[rt])
        v.raw = ~g_cpu->r[rt];
    pgxp_gte_set(rd, &v);
}

void pgxp_swc2(uint32_t addr, int rd) {
    PgxpVtx *s = mem_slot(addr);
    if (s)
        *s = g_gte[rd == 15 ? 2 : rd - 12];
}

void pgxp_lwc2(int rd, uint32_t addr) {
    PgxpVtx *s = mem_slot(addr);
    PgxpVtx v = s ? *s : (PgxpVtx){0};
    uint32_t cur = mem_r32(addr);
    if (v.raw != cur)
        v.raw = ~cur;
    pgxp_gte_set(rd, &v);
}

void pgxp_lw(int rt, uint32_t addr) {
    if (rt == 0)
        return;
    PgxpVtx *s = mem_slot(addr);
    g_gpr[rt] = s ? *s : (PgxpVtx){0};
}

void pgxp_sw(uint32_t addr, int rt) {
    PgxpVtx *s = mem_slot(addr);
    if (!s)
        return;
    if (rt != 0 && g_gpr[rt].raw == g_cpu->r[rt])
        *s = g_gpr[rt];
    else
        s->raw = ~mem_r32(addr); /* overwritten by an untracked value */
}

void pgxp_mov(int rd, int rs) {
    if (rd != 0)
        g_gpr[rd] = g_gpr[rs];
}

bool pgxp_gte_triangle(const uint32_t sxy[3],PgxpVtx out[3]) {
    for(int i=0;i<3;i++) {
        if(!g_gte[i].valid || g_gte[i].raw!=sxy[i])return false;
        out[i]=g_gte[i];
    }
    return true;
}

bool pgxp_billboard_corner(uint32_t packet,int rd,uint32_t raw) {
    uint32_t p=packet&0x1fffffffu;
    if(rd<=0 || rd>=32 || (p&3) || p<4 || p>sizeof g_ram-40)return false;
    PgxpVtx v[3];
    for(int i=0;i<3;i++) {
        uint32_t a=p+8u+8u*(uint32_t)i;
        if(!pgxp_lookup(a,mem_r32(a),&v[i]) || !isfinite(v[i].x) || !isfinite(v[i].y))return false;
    }
    /* This billboard projects three corners at shared Z, then explicitly
     * joins right X and bottom Y. Fractional matrix terms can leave a small
     * skew in the unused components; carry the actual component join.
     * Refuse stale, nonrectangular raw or mixed-domain source shadows. */
    if(v[0].w<=0 || !isfinite(v[0].w) || (v[0].space!=1 && v[0].space!=2) ||
       v[0].w!=v[1].w || v[0].w!=v[2].w ||
       v[0].space!=v[1].space || v[0].space!=v[2].space ||
       (v[0].raw&0xffff0000u)!=(v[1].raw&0xffff0000u) ||
       (v[0].raw&0xffffu)!=(v[2].raw&0xffffu) ||
       raw!=((v[1].raw&0xffffu)|(v[2].raw&0xffff0000u)))return false;
    PgxpVtx corner=v[1];corner.y=v[2].y;corner.raw=raw;
    g_gpr[rd]=corner;return true;
}
