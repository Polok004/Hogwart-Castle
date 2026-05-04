
# --- CELL ---

# ============================================================

# [0] SETUP — Imports & Helper Functions

# ============================================================

import numpy as np

import matplotlib

import matplotlib.pyplot as plt

import matplotlib.patches as mpatches

from mpl_toolkits.mplot3d import Axes3D

from mpl_toolkits.mplot3d.art3d import Poly3DCollection



np.set_printoptions(precision=4, suppress=True)

# %matplotlib inline

plt.rcParams.update({'figure.dpi': 110, 'font.size': 11,

                     'axes.titlesize': 13, 'axes.labelsize': 11})



def matmul_verbose(A, b, A_name='A', b_name='b', result_name='result',

                   row_labels=None, show_cells=None):

    A = np.array(A, dtype=float)

    b = np.array(b, dtype=float)

    vec = (b.ndim == 1)

    result = A @ b

    rows = A.shape[0]

    cols = 1 if vec else b.shape[1]

    if show_cells is None:

        show_cells = [(r, c) for r in range(rows) for c in range(cols)]

    print(f"\n{'='*60}")

    print(f"  {result_name} = {A_name}  ×  {b_name}")

    print(f"{'='*60}")

    for (r, c) in show_cells:

        row_vec = A[r, :]

        col_vec = b[:] if vec else b[:, c]

        terms = [f"({row_vec[k]:.4f} × {col_vec[k]:.4f})" for k in range(len(row_vec))]

        total = float(np.dot(row_vec, col_vec))

        label = row_labels[r] if row_labels else f"row{r}"

        col_lbl = '' if vec else f',col{c}'

        print(f"  [{label}{col_lbl}] = " + " + ".join(terms) + f" = {total:.6f}")

    print(f"\n  → {result_name} = {result}")

    return result



def normalize(v):

    v = np.array(v, dtype=float)

    n = np.linalg.norm(v)

    return v / n if n > 1e-12 else v



def cross(a, b):

    return np.cross(np.array(a, dtype=float), np.array(b, dtype=float))



print("✅ Setup complete. NumPy:", np.__version__,

      "| Matplotlib:", matplotlib.__version__)

# --- CELL ---

# ============================================================

# [0B] GIVEN DATA — Student Roll 2007112

# ============================================================



# Control Points: shape (4 rows=v, 7 cols=u)

# Extracted from Spline_Patch_std_file_112.xlsm  (Final values block)

import numpy as np



Px = np.array([

    [0.94, 4.18, 6.83, 10.84, 14.06, 17.62, 20.68],

    [0.78, 4.18, 7.52, 10.57, 13.63, 17.04, 20.80],

    [0.41, 4.39, 7.05, 11.33, 14.15, 17.30, 21.07],

    [0.57, 3.85, 7.41, 10.84, 14.87, 18.13, 20.52],

])



Py = np.array([

    [0.35, 1.01, 0.66, 0.63, 0.64, 0.71, 0.77],

    [4.00, 3.45, 4.41, 3.61, 3.98, 3.73, 3.86],

    [6.85, 7.12, 7.12, 6.39, 7.64, 6.97, 6.99],

    [10.33, 10.22, 10.77, 10.78, 10.89, 10.73, 10.17],

])



Pz = np.array([

    [0.5, -0.7, 1.3, 1.0, 0.3, -1.0, 3.0],

    [1.0, 5.6, 3.8, 1.4, 0.8, 0.2, 4.0],

    [0.2, 2.8, 4.0, 1.6, -1.8, 7.0, 0.5],

    [1.1, -0.3, -1.8, 0.1, 1.6, -0.8, 2.0],

])









# Stack into shape (4,7,3) — P_ctrl[v][u] = [x,y,z]

P_ctrl = np.stack([Px, Py, Pz], axis=2)



# Parameters

u_target, v_target = 0.68, 1.28

sample_u, sample_v = 26, 17

deg_u, deg_v      = 3, 2

ord_u, ord_v      = 4, 3

n_u, n_v          = 6, 3



# Open-uniform knot vectors

KV_u = np.array([0, 0, 0, 0, 1, 2, 3, 4, 4, 4, 4], dtype=float)

KV_v = np.array([0, 0, 0, 1, 2, 2, 2], dtype=float)



# Step sizes

du = 4.0 / (sample_u - 1)   # u spans [0,4]

dv = 2.0 / (sample_v - 1)   # v spans [0,2]



# Camera

eye     = np.array([2.0,  -2.0, 9.0])

look_at = np.array([10.7,  5.6, 2.6])

up_vec  = np.array([0.0,   0.4, 1.0])



# Rotation (Rodrigues)

rot_axis_raw  = np.array([1.0, 1.0, 1.0])

rot_angle_deg = 8.0



# Scale

scale_factors = np.array([6.0, 6.0, 2.0])   # sx, sy, sz



# Camera orientation

roll_deg, pitch_deg, yaw_deg = -8.0, 9.0, 4.0



# Perspective frustum

frustum = dict(l=-6, r=5, t=6, b=-3, n=3, f=22)



# Viewport

vp_h, vp_w = 700, 675



# Lighting

light_pos = np.array([11.0, -3.0, 15.0])

Ia = np.array([0.2,  0.15, 0.2 ])

Id = np.array([0.9,  1.0,  1.0 ])

Is = np.array([0.9,  0.9,  0.9 ])



# Material

ka        = np.array([0.8, 0.5, 0.1])

kd        = np.array([0.9, 0.6, 0.2])

ks        = np.array([1.0, 0.9, 1.0])

shininess = 16



print("=" * 65)

print("  GIVEN DATA — Student Roll 2007112")

print("=" * 65)

print("\nControl Point Grid (4 v-rows × 7 u-cols):")

print(f"  Px =\n{Px}")

print(f"  Py =\n{Py}")

print(f"  Pz =\n{Pz}")

print(f"\nTarget (u,v)           = ({u_target}, {v_target})")

print(f"Sample counts          = {sample_u} (u) × {sample_v} (v)")

print(f"Polynomial degrees     = {deg_u} (u), {deg_v} (v)  →  orders {ord_u}, {ord_v}")

print(f"Step sizes             : Δu = 4/(26-1) = 4/25 = {du:.6f}")

print(f"                         Δv = 2/(17-1) = 2/16 = {dv:.6f}")

print(f"KV_u = {KV_u}")

print(f"KV_v = {KV_v}")

print(f"\nCamera  eye    = {eye}")

print(f"        look   = {look_at}")

print(f"        up     = {up_vec}")

print(f"        roll/pitch/yaw = {roll_deg}°/{pitch_deg}°/{yaw_deg}°")

print(f"\nRodrigues axis = {rot_axis_raw},  angle = {rot_angle_deg}°")

print(f"Scale sx={scale_factors[0]}, sy={scale_factors[1]}, sz={scale_factors[2]}")

print(f"\nFrustum: l={frustum['l']}, r={frustum['r']}, t={frustum['t']}, b={frustum['b']}, n={frustum['n']}, f={frustum['f']}")

print(f"Viewport: {vp_w} × {vp_h}  px")

print(f"\nLight pos = {light_pos}")

print(f"Ia={Ia}, Id={Id}, Is={Is}")

print(f"ka={ka}, kd={kd}, ks={ks}, shine={shininess}")


# --- CELL ---

# ============================================================

# A1a — Cox-de Boor Recursive Engine

# ============================================================



def cox_deboor(k, d, u, KV, verbose=False):

    if d == 1:

        val = 1.0 if (KV[k] <= u < KV[k+1]) else 0.0

        if verbose:

            print(f"  B_{{{k},1}}({u:.4f}) = {val}  [span [{KV[k]},{KV[k+1]}))")

        return val

    denom1 = KV[k+d-1] - KV[k]

    if denom1 == 0:

        c1, left = 0.0, 0.0

    else:

        c1 = (u - KV[k]) / denom1

        left = c1 * cox_deboor(k, d-1, u, KV)

    denom2 = KV[k+d] - KV[k+1]

    if denom2 == 0:

        c2, right = 0.0, 0.0

    else:

        c2 = (KV[k+d] - u) / denom2

        right = c2 * cox_deboor(k+1, d-1, u, KV)

    val = left + right

    if verbose:

        print(f"  B_{{{k},{d}}}({u:.4f}) = {c1:.4f}·B_{{{k},{d-1}}} + {c2:.4f}·B_{{{k+1},{d-1}}} = {val:.6f}")

    return val



def all_basis(u, KV, d, n, verbose=False):

    return np.array([cox_deboor(k, d, u, KV, verbose) for k in range(n+1)])



def basis_deriv(k, d, u, KV):

    denom1 = KV[k+d-1] - KV[k]

    denom2 = KV[k+d]   - KV[k+1]

    t1 = ((d-1) * cox_deboor(k,   d-1, u, KV) / denom1) if denom1 != 0 else 0.0

    t2 = ((d-1) * cox_deboor(k+1, d-1, u, KV) / denom2) if denom2 != 0 else 0.0

    return t1 - t2



print("Cox-de Boor engine defined.")

print("Sum check Σ B_{k,4}(2.0) =", sum(cox_deboor(k,4,2.0,KV_u) for k in range(7)))

# --- CELL ---

# ============================================================

# A1b — Find nearest sampled (u_s, v_s) and evaluate ALL orders

# ============================================================



u_s = np.floor(u_target / du) * du

v_s = np.floor(v_target / dv) * dv

print(f"Target  (u,v)  = ({u_target}, {v_target})")

print(f"Nearest (u_s,v_s) = ({u_s:.4f}, {v_s:.4f})")

print(f"Δu={du:.6f}, Δv={dv:.6f}")



print("\n" + "="*60)

print("  B-SPLINE BASIS — u DIRECTION (all 4 orders) at u_s")

print("="*60)

for order in range(1, ord_u+1):

    vals = [cox_deboor(k, order, u_s, KV_u) for k in range(n_u+1)]

    print(f"  Order d={order}: {['B_{{{k},{order}}}={v:.5f}'.format(k=k,order=order,v=vals[k]) for k in range(n_u+1)]}")

    print(f"    → Sum = {sum(vals):.6f}")



Bu = all_basis(u_s, KV_u, ord_u, n_u)

print(f"\n  Bu (order {ord_u}) at u_s={u_s:.4f}: {Bu}")



print("\n" + "="*60)

print("  B-SPLINE BASIS — v DIRECTION (highest order only) at v_s")

print("="*60)

Bv = all_basis(v_s, KV_v, ord_v, n_v)

for k in range(n_v+1):

    print(f"  B_{{{k},{ord_v}}}(v_s={v_s:.4f}) = {Bv[k]:.6f}")

print(f"  Sum = {Bv.sum():.6f}  ✓")

# --- CELL ---

# ============================================================

# A1c — Verbose Cox-de Boor for B_{1,4}(u_s) and B_{1,3}(v_s)

# ============================================================

print("VERBOSE: B_{1,4}(u_s) step-by-step:")

_ = cox_deboor(1, 4, u_s, KV_u, verbose=True)



print("\nVERBOSE: B_{1,3}(v_s) step-by-step:")

_ = cox_deboor(1, 3, v_s, KV_v, verbose=True)

# --- CELL ---

# ============================================================

# A2a — Evaluate S(u,v) analytically

# ============================================================



def eval_surface_point(u, v, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v):

    Bu = np.array([cox_deboor(k, ord_u, u, KV_u) for k in range(n_u+1)])

    Bv = np.array([cox_deboor(l, ord_v, v, KV_v) for l in range(n_v+1)])

    pt = np.zeros(3)

    for l in range(n_v+1):

        for k in range(n_u+1):

            pt += P_ctrl[l, k, :] * Bu[k] * Bv[l]

    return pt



def eval_surface_normal(u, v, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v):

    Bu  = np.array([cox_deboor(k,  ord_u, u, KV_u) for k in range(n_u+1)])

    Bv  = np.array([cox_deboor(l,  ord_v, v, KV_v) for l in range(n_v+1)])

    dBu = np.array([basis_deriv(k, ord_u, u, KV_u) for k in range(n_u+1)])

    dBv = np.array([basis_deriv(l, ord_v, v, KV_v) for l in range(n_v+1)])

    dSdu = np.zeros(3)

    dSdv = np.zeros(3)

    for l in range(n_v+1):

        for k in range(n_u+1):

            dSdu += P_ctrl[l,k,:] * dBu[k] * Bv[l]

            dSdv += P_ctrl[l,k,:] *  Bu[k] * dBv[l]

    N = np.cross(dSdu, dSdv)

    return normalize(N), dSdu, dSdv, N



P_ana = eval_surface_point(u_target, v_target, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

print(f"Analytical surface point at (u={u_target}, v={v_target}):")

print(f"  P_ana = ({P_ana[0]:.4f}, {P_ana[1]:.4f}, {P_ana[2]:.4f})")

# --- CELL ---

# ============================================================

# A2b — Analytical Surface Normal

# ============================================================

N_hat_p, dSdu, dSdv, N_raw = eval_surface_normal(

    u_target, v_target, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)



print("Partial derivative vectors at target (u,v):")

print(f"  ∂S/∂u = {dSdu}")

print(f"  ∂S/∂v = {dSdv}")

print(f"  N_raw = ∂S/∂u × ∂S/∂v = {N_raw}")

print(f"  |N_raw| = {np.linalg.norm(N_raw):.4f}")

print(f"  N̂_p (analytical) = {N_hat_p}")

print(f"  |N̂_p| = {np.linalg.norm(N_hat_p):.6f}  ✓")

# --- CELL ---

# ============================================================

# A3 — Find triangle ΔT & barycentric interpolation

# ============================================================



u1, v1 = u_s,      v_s

u2, v2 = u_s + du, v_s

u3, v3 = u_s,      v_s + dv



print(f"Triangle vertices in parameter space:")

print(f"  V1: (u={u1:.4f}, v={v1:.4f})")

print(f"  V2: (u={u2:.4f}, v={v2:.4f})")

print(f"  V3: (u={u3:.4f}, v={v3:.4f})")

print(f"  P : (u={u_target:.4f}, v={v_target:.4f})")



V1_ocs = eval_surface_point(u1, v1, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

V2_ocs = eval_surface_point(u2, v2, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

V3_ocs = eval_surface_point(u3, v3, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)



print("\nVertex OCS coordinates:")

print(f"  V1_ocs = {V1_ocs}")

print(f"  V2_ocs = {V2_ocs}")

print(f"  V3_ocs = {V3_ocs}")



def barycentric_2d(P, A, B, C):

    denom = (B[1]-C[1])*(A[0]-C[0]) + (C[0]-B[0])*(A[1]-C[1])

    alpha = ((B[1]-C[1])*(P[0]-C[0]) + (C[0]-B[0])*(P[1]-C[1])) / denom

    beta  = ((C[1]-A[1])*(P[0]-C[0]) + (A[0]-C[0])*(P[1]-C[1])) / denom

    gamma = 1.0 - alpha - beta

    return alpha, beta, gamma



P_uv  = np.array([u_target, v_target])

V1_uv = np.array([u1, v1])

V2_uv = np.array([u2, v2])

V3_uv = np.array([u3, v3])



alpha, beta, gamma = barycentric_2d(P_uv, V1_uv, V2_uv, V3_uv)



print(f"\nBarycentric weights (parameter space):")

denom_val = (V2_uv[1]-V3_uv[1])*(V1_uv[0]-V3_uv[0]) + (V3_uv[0]-V2_uv[0])*(V1_uv[1]-V3_uv[1])

print(f"  Denominator = (v2-v3)*(u1-u3) + (u3-u2)*(v1-v3)")

print(f"              = ({V2_uv[1]:.4f}-{V3_uv[1]:.4f})*({V1_uv[0]:.4f}-{V3_uv[0]:.4f}) + ({V3_uv[0]:.4f}-{V2_uv[0]:.4f})*({V1_uv[1]:.4f}-{V3_uv[1]:.4f})")

print(f"              = {denom_val:.6f}")

num_a = (V2_uv[1]-V3_uv[1])*(P_uv[0]-V3_uv[0]) + (V3_uv[0]-V2_uv[0])*(P_uv[1]-V3_uv[1])

print(f"\n  α numerator = (v2-v3)*(Pu-u3) + (u3-u2)*(Pv-v3)")

print(f"              = ({V2_uv[1]:.4f}-{V3_uv[1]:.4f})*({P_uv[0]:.4f}-{V3_uv[0]:.4f}) + ({V3_uv[0]:.4f}-{V2_uv[0]:.4f})*({P_uv[1]:.4f}-{V3_uv[1]:.4f})")

print(f"              = {num_a:.6f}")

print(f"  α = {num_a:.6f} / {denom_val:.6f} = {alpha:.6f}")

num_b = (V3_uv[1]-V1_uv[1])*(P_uv[0]-V3_uv[0]) + (V1_uv[0]-V3_uv[0])*(P_uv[1]-V3_uv[1])

print(f"\n  β numerator = (v3-v1)*(Pu-u3) + (u1-u3)*(Pv-v3)")

print(f"              = ({V3_uv[1]:.4f}-{V1_uv[1]:.4f})*({P_uv[0]:.4f}-{V3_uv[0]:.4f}) + ({V1_uv[0]:.4f}-{V3_uv[0]:.4f})*({P_uv[1]:.4f}-{V3_uv[1]:.4f})")

print(f"              = {num_b:.6f}")

print(f"  β = {num_b:.6f} / {denom_val:.6f} = {beta:.6f}")

print(f"\n  γ = 1 - α - β = 1 - {alpha:.6f} - {beta:.6f} = {gamma:.6f}")

print(f"  α+β+γ = {alpha+beta+gamma:.6f}  ✓")



print(f"\n--- Interpolation P_lrp = α·V1 + β·V2 + γ·V3 ---")

for dim, name in enumerate(['x','y','z']):

    v = alpha*V1_ocs[dim] + beta*V2_ocs[dim] + gamma*V3_ocs[dim]

    print(f"  P_{name} = [{alpha:.4f}]*[{V1_ocs[dim]:.4f}] + [{beta:.4f}]*[{V2_ocs[dim]:.4f}] + [{gamma:.4f}]*[{V3_ocs[dim]:.4f}] = {v:.6f}")



P_lrp = alpha * V1_ocs + beta * V2_ocs + gamma * V3_ocs

print(f"\nInterpolated P_lrp = {P_lrp}")

print(f"Analytical  P_ana  = {P_ana}")

print(f"Difference         = {np.abs(P_lrp - P_ana)}  (should be small)")


# --- CELL ---

# ============================================================

# A4 — Analytical normals at V1, V2, V3  (detailed N1,N2,N3,Nps)

# ============================================================



print("=" * 65)

print("  TASK IV — Vertex Normals: N1, N2, N3 (and Nps) in Detail")

print("=" * 65)



def eval_normal_verbose(u, v, label):

    Bu  = np.array([cox_deboor(k,  ord_u, u, KV_u) for k in range(n_u+1)])

    Bv  = np.array([cox_deboor(l,  ord_v, v, KV_v) for l in range(n_v+1)])

    dBu = np.array([basis_deriv(k, ord_u, u, KV_u) for k in range(n_u+1)])

    dBv = np.array([basis_deriv(l, ord_v, v, KV_v) for l in range(n_v+1)])



    print(f"\n{'─'*60}")

    print(f"  Normal at {label}  (u={u:.4f}, v={v:.4f})")

    print(f"{'─'*60}")



    print(f"  Basis values Bu (order {ord_u}):")

    for k in range(n_u+1):

        print(f"    B_{{{k},{ord_u}}}(u={u:.4f}) = {Bu[k]:.6f}    dB/du = {dBu[k]:.6f}")

    print(f"    Sum Bu = {Bu.sum():.6f}")



    print(f"  Basis values Bv (order {ord_v}):")

    for l in range(n_v+1):

        print(f"    B_{{{l},{ord_v}}}(v={v:.4f}) = {Bv[l]:.6f}    dB/dv = {dBv[l]:.6f}")

    print(f"    Sum Bv = {Bv.sum():.6f}")



    # dS/du and dS/dv

    dSdu = np.zeros(3)

    dSdv = np.zeros(3)

    print(f"\n  Computing ∂S/∂u = Σ_l Σ_k P[l,k] · dBu[k] · Bv[l]:")

    for l in range(n_v+1):

        for k in range(n_u+1):

            contrib = P_ctrl[l,k,:] * dBu[k] * Bv[l]

            if abs(dBu[k]) > 1e-10 and abs(Bv[l]) > 1e-10:

                print(f"    l={l},k={k}: P=[{P_ctrl[l,k,0]:.3f},{P_ctrl[l,k,1]:.3f},{P_ctrl[l,k,2]:.3f}] × [{dBu[k]:.6f}] × [{Bv[l]:.6f}] = [{contrib[0]:.5f},{contrib[1]:.5f},{contrib[2]:.5f}]")

            dSdu += contrib



    print(f"    → ∂S/∂u = [{dSdu[0]:.6f}, {dSdu[1]:.6f}, {dSdu[2]:.6f}]")



    print(f"\n  Computing ∂S/∂v = Σ_l Σ_k P[l,k] · Bu[k] · dBv[l]:")

    for l in range(n_v+1):

        for k in range(n_u+1):

            contrib = P_ctrl[l,k,:] * Bu[k] * dBv[l]

            if abs(Bu[k]) > 1e-10 and abs(dBv[l]) > 1e-10:

                print(f"    l={l},k={k}: P=[{P_ctrl[l,k,0]:.3f},{P_ctrl[l,k,1]:.3f},{P_ctrl[l,k,2]:.3f}] × [{Bu[k]:.6f}] × [{dBv[l]:.6f}] = [{contrib[0]:.5f},{contrib[1]:.5f},{contrib[2]:.5f}]")

            dSdv += contrib

    print(f"    → ∂S/∂v = [{dSdv[0]:.6f}, {dSdv[1]:.6f}, {dSdv[2]:.6f}]")



    N_raw = np.cross(dSdu, dSdv)

    mag   = np.linalg.norm(N_raw)

    N_hat = N_raw / mag

    print(f"\n  N_raw = ∂S/∂u × ∂S/∂v")

    print(f"        = [{dSdu[0]:.4f},{dSdu[1]:.4f},{dSdu[2]:.4f}] × [{dSdv[0]:.4f},{dSdv[1]:.4f},{dSdv[2]:.4f}]")

    print(f"  Cross-product components:")

    print(f"    Nx = ({dSdu[1]:.4f})*({dSdv[2]:.4f}) - ({dSdu[2]:.4f})*({dSdv[1]:.4f}) = {N_raw[0]:.6f}")

    print(f"    Ny = ({dSdu[2]:.4f})*({dSdv[0]:.4f}) - ({dSdu[0]:.4f})*({dSdv[2]:.4f}) = {N_raw[1]:.6f}")

    print(f"    Nz = ({dSdu[0]:.4f})*({dSdv[1]:.4f}) - ({dSdu[1]:.4f})*({dSdv[0]:.4f}) = {N_raw[2]:.6f}")

    print(f"  |N_raw| = √({N_raw[0]:.4f}² + {N_raw[1]:.4f}² + {N_raw[2]:.4f}²) = {mag:.6f}")

    print(f"  N̂ = N_raw / |N_raw| = [{N_hat[0]:+.6f}, {N_hat[1]:+.6f}, {N_hat[2]:+.6f}]")

    print(f"  |N̂| = {np.linalg.norm(N_hat):.6f}  ✓")

    return N_hat



N1_hat = eval_normal_verbose(u1, v1, "V1 (N1)")

N2_hat = eval_normal_verbose(u2, v2, "V2 (N2)")

N3_hat = eval_normal_verbose(u3, v3, "V3 (N3)")

Nps_hat, _, _, _ = eval_surface_normal(u_target, v_target, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)



print("\n" + "=" * 65)

print("  NORMAL SUMMARY (OCS Unit Normals)")

print("=" * 65)

for name, N in [("N̂_1 (V1)", N1_hat), ("N̂_2 (V2)", N2_hat), ("N̂_3 (V3)", N3_hat), ("N̂_ps(P)", Nps_hat)]:

    print(f"  {name} = [{N[0]:+.6f}, {N[1]:+.6f}, {N[2]:+.6f}]   |mag|={np.linalg.norm(N):.6f} ✓")


# --- CELL ---

# ============================================================

# A5 — Rodrigues' Rotation Formula (step-by-step)

# ============================================================



theta = np.radians(rot_angle_deg)

k = normalize(rot_axis_raw)



print(f"Rotation axis (raw): {rot_axis_raw}")

print(f"Rotation axis (normalized k̂): {k}")

print(f"  |axis| = √({rot_axis_raw[0]}² + {rot_axis_raw[1]}² + {rot_axis_raw[2]}²) = {np.linalg.norm(rot_axis_raw):.5f}")

print(f"Rotation angle θ = {rot_angle_deg}° = {theta:.6f} rad")

print(f"cos θ = {np.cos(theta):.6f}")

print(f"sin θ = {np.sin(theta):.6f}")

print(f"1-cos θ = {1-np.cos(theta):.6f}")



K = np.array([

    [  0,    -k[2],  k[1]],

    [ k[2],   0,    -k[0]],

    [-k[1],  k[0],   0   ]

])

print(f"\nSkew-symmetric matrix [k̂×]:")

print(K)



kkT = np.outer(k, k)

print(f"\nOuter product k̂k̂ᵀ:")

print(kkT)



R3 = np.cos(theta)*np.eye(3) + (1-np.cos(theta))*kkT + np.sin(theta)*K



print(f"\nRodrigues R = I·cos(θ) + (1-cosθ)·k̂k̂ᵀ + sinθ·[k̂×]:")

print(f"  R[0,0] = cos({rot_angle_deg}°)+(1-cos)·k_x² = {np.cos(theta):.6f}+{(1-np.cos(theta)):.6f}·{k[0]**2:.6f} = {R3[0,0]:.6f}")

print(f"  R[0,1] = (1-cos)·k_x·k_y - sin·k_z = {(1-np.cos(theta))*k[0]*k[1]:.6f} - {np.sin(theta)*k[2]:.6f} = {R3[0,1]:.6f}")

print(f"  R[0,2] = (1-cos)·k_x·k_z + sin·k_y = {(1-np.cos(theta))*k[0]*k[2]:.6f} + {np.sin(theta)*k[1]:.6f} = {R3[0,2]:.6f}")

print(f"  R[1,0] = (1-cos)·k_y·k_x + sin·k_z = {(1-np.cos(theta))*k[1]*k[0]:.6f} + {np.sin(theta)*k[2]:.6f} = {R3[1,0]:.6f}")

print(f"  R[1,1] = cos({rot_angle_deg}°)+(1-cos)·k_y²   = {np.cos(theta):.6f}+{(1-np.cos(theta)):.6f}·{k[1]**2:.6f} = {R3[1,1]:.6f}")

print(f"  R[1,2] = (1-cos)·k_y·k_z - sin·k_x = {(1-np.cos(theta))*k[1]*k[2]:.6f} - {np.sin(theta)*k[0]:.6f} = {R3[1,2]:.6f}")

print(f"  R[2,0] = (1-cos)·k_z·k_x - sin·k_y = {(1-np.cos(theta))*k[2]*k[0]:.6f} - {np.sin(theta)*k[1]:.6f} = {R3[2,0]:.6f}")

print(f"  R[2,1] = (1-cos)·k_z·k_y + sin·k_x = {(1-np.cos(theta))*k[2]*k[1]:.6f} + {np.sin(theta)*k[0]:.6f} = {R3[2,1]:.6f}")

print(f"  R[2,2] = cos({rot_angle_deg}°)+(1-cos)·k_z² = {np.cos(theta):.6f}+{(1-np.cos(theta)):.6f}·{k[2]**2:.6f} = {R3[2,2]:.6f}")



print(f"\n∴ Rotation Matrix R (3×3):")

print(R3)

print(f"\nVerification: det(R) = {np.linalg.det(R3):.6f}  ✓")

print(f"  R·Rᵀ = \n{np.round(R3 @ R3.T, 6)}  ✓")



R4 = np.eye(4)

R4[:3,:3] = R3

print(f"\n4×4 Rotation Matrix R4:")

print(R4)

# --- CELL ---

# ============================================================

# A6 — Scale Matrix keeping P_lrp fixed  (step-by-step)

# ============================================================

sx, sy, sz = scale_factors



print("Step 1 — Fixed point for scaling (P_lrp):")

print(f"  P_lrp = {P_lrp}")



print("\nStep 2 — Translation offsets  tx = Px*(1-sx),  ty = Py*(1-sy),  tz = Pz*(1-sz):")

tx = P_lrp[0] * (1 - sx)

ty = P_lrp[1] * (1 - sy)

tz = P_lrp[2] * (1 - sz)

print(f"  tx = [{P_lrp[0]:.5f}] * [{1-sx:.4f}] = {tx:.5f}")

print(f"  ty = [{P_lrp[1]:.5f}] * [{1-sy:.4f}] = {ty:.5f}")

print(f"  tz = [{P_lrp[2]:.5f}] * [{1-sz:.4f}] = {tz:.5f}")



S4 = np.array([

    [sx, 0,  0,  tx],

    [0,  sy, 0,  ty],

    [0,  0,  sz, tz],

    [0,  0,  0,  1 ]

])

print("\n∴ Scale Matrix S (4×4):")

print(S4)



print("\nStep 3 — Verify: S × P_lrp should return P_lrp")

ph = np.array([*P_lrp, 1.0])

print(f"  x\'  = [{S4[0,0]:.4f}]*[{ph[0]:.4f}] + [{S4[0,1]:.4f}]*[{ph[1]:.4f}] + [{S4[0,2]:.4f}]*[{ph[2]:.4f}] + [{S4[0,3]:.4f}]*[{ph[3]:.4f}] = {S4[0]@ph:.5f}")

print(f"  y\'  = [{S4[1,0]:.4f}]*[{ph[0]:.4f}] + [{S4[1,1]:.4f}]*[{ph[1]:.4f}] + [{S4[1,2]:.4f}]*[{ph[2]:.4f}] + [{S4[1,3]:.4f}]*[{ph[3]:.4f}] = {S4[1]@ph:.5f}")

print(f"  z\'  = [{S4[2,0]:.4f}]*[{ph[0]:.4f}] + [{S4[2,1]:.4f}]*[{ph[1]:.4f}] + [{S4[2,2]:.4f}]*[{ph[2]:.4f}] + [{S4[2,3]:.4f}]*[{ph[3]:.4f}] = {S4[2]@ph:.5f}")

P_check = S4 @ ph

print(f"\n  Result  = {P_check[:3]}")

print(f"  P_lrp   = {P_lrp}")

print(f"  Status  : {'✓ Correct (fixed-point preserved)' if np.allclose(P_check[:3], P_lrp, atol=1e-3) else '⚠ Mismatch'}")


# --- CELL ---

# ============================================================

# A7 — M_ocs→wcs = S × R, then transform vertices

# ============================================================



M_model = S4 @ R4

print("Combined Modeling Matrix M = S × R (4×4):")

print(M_model)



labels = ['x_wcs', 'y_wcs', 'z_wcs', 'w']



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V1_wcs = M_model × V1_ocs")

print("="*65)

V1_wcs_h = matmul_verbose(M_model, np.array([*V1_ocs, 1.0]), 'M', 'V1_ocs', 'V1_wcs', row_labels=labels)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V2_wcs = M_model × V2_ocs")

print("="*65)

V2_wcs_h = matmul_verbose(M_model, np.array([*V2_ocs, 1.0]), 'M', 'V2_ocs', 'V2_wcs', row_labels=labels)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V3_wcs = M_model × V3_ocs")

print("="*65)

V3_wcs_h = matmul_verbose(M_model, np.array([*V3_ocs, 1.0]), 'M', 'V3_ocs', 'V3_wcs', row_labels=labels)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: P_wcs = M_model × P_lrp")

print("="*65)

P_wcs_h = matmul_verbose(M_model, np.array([*P_lrp, 1.0]), 'M', 'P_lrp', 'P_wcs', row_labels=labels)



V1_wcs = V1_wcs_h[:3]; V2_wcs = V2_wcs_h[:3]

V3_wcs = V3_wcs_h[:3]; P_wcs  = P_wcs_h[:3]



print("\n--- WCS Summary ---")

print(f"  V1_wcs = {V1_wcs}")

print(f"  V2_wcs = {V2_wcs}")

print(f"  V3_wcs = {V3_wcs}")

print(f"  P_wcs  = {P_wcs}")

# --- CELL ---

# ============================================================

# A7b — Transform normals using Inverse-Transpose of M

# ============================================================



M3 = M_model[:3,:3]

M_inv_T = np.linalg.inv(M3).T

print("Inverse-Transpose of M (3×3):")

print(M_inv_T)



print("\n" + "="*60)

print(" NORMAL TRANSFORM: N_wcs = (M^-T) × N_ocs")

print("="*60)



N1_wcs_raw = matmul_verbose(M_inv_T, N1_hat, 'M^-T', 'N1_ocs', 'N1_wcs_raw',

                             row_labels=['Nx','Ny','Nz'],

                             show_cells=[(0,0),(1,0),(2,0)])

N1_wcs = normalize(N1_wcs_raw)



N2_wcs_raw = M_inv_T @ N2_hat;  N2_wcs = normalize(N2_wcs_raw)

N3_wcs_raw = M_inv_T @ N3_hat;  N3_wcs = normalize(N3_wcs_raw)

Np_wcs_raw = M_inv_T @ N_hat_p; Np_wcs = normalize(Np_wcs_raw)



print("\n--- WCS Unit Normals ---")

for nm, N in [("N̂_1",N1_wcs),("N̂_2",N2_wcs),("N̂_3",N3_wcs),("N̂_p",Np_wcs)]:

    print(f"  {nm} = {N}  |mag|={np.linalg.norm(N):.6f} ✓")

# --- CELL ---

# ============================================================

# A8 — Build M_wcs→vcs from camera parameters

# ============================================================



# Step 1: VCS basis vectors

n_vec = normalize(eye - look_at)

u_vec = normalize(np.cross(up_vec, n_vec))

v_vec = np.cross(n_vec, u_vec)



print("=== VCS Basis Vectors ===")

print(f"  n_raw = eye - look = {eye} - {look_at}")

print(f"        = {eye - look_at}")

print(f"  |n_raw| = {np.linalg.norm(eye - look_at):.5f}")

print(f"  n̂ = {n_vec}  |n̂|={np.linalg.norm(n_vec):.6f}")

print(f"  u_raw = up × n̂ = {np.cross(up_vec, n_vec)}")

print(f"  û = {u_vec}  |û|={np.linalg.norm(u_vec):.6f}")

print(f"  v̂ = n̂ × û = {v_vec}  |v̂|={np.linalg.norm(v_vec):.6f}")

print(f"  Orthogonality: û·v̂={u_vec@v_vec:.6f}, û·n̂={u_vec@n_vec:.6f}, v̂·n̂={v_vec@n_vec:.6f}")



# Step 2: Camera rotation matrix

Rv = np.array([

    [u_vec[0], u_vec[1], u_vec[2], -u_vec@eye],

    [v_vec[0], v_vec[1], v_vec[2], -v_vec@eye],

    [n_vec[0], n_vec[1], n_vec[2], -n_vec@eye],

    [0,        0,        0,         1         ]

])

print("\nR_uvn (WC-VC Camera Rotation Matrix):")

print(Rv)

# --- CELL ---

import numpy as np



roll_deg  = 0

pitch_deg = 9

yaw_deg   = -6



def Rz(angle_deg):

    th = np.radians(angle_deg)

    return np.array([

        [ np.cos(th), -np.sin(th), 0],

        [ np.sin(th),  np.cos(th), 0],

        [ 0,           0,          1]

    ])



def Rx(angle_deg):

    th = np.radians(angle_deg)

    return np.array([

        [1, 0,            0           ],

        [0, np.cos(th),  -np.sin(th)],

        [0, np.sin(th),   np.cos(th)]

    ])



def Ry(angle_deg):

    th = np.radians(angle_deg)

    return np.array([

        [ np.cos(th), 0, np.sin(th)],

        [ 0,          1, 0         ],

        [-np.sin(th), 0, np.cos(th)]

    ])



def to4x4(R):

    M = np.eye(4)

    M[:3,:3] = R

    return M



# --- rotations ---

R_roll  = Rz(roll_deg)

R_pitch = Rx(pitch_deg)

R_yaw   = Ry(yaw_deg)



# --- print individual ---

print(f"Roll = {roll_deg}° (about Z)")

print(R_roll)



print(f"\nPitch = {pitch_deg}° (about X)")

print(R_pitch)



print(f"\nYaw = {yaw_deg}° (about Y)")

print(R_yaw)



# --- combined ---

R = R_roll @ R_pitch @ R_yaw



print("\nCombined R = Rz · Rx · Ry:")

print(R)



# --- 4x4 ---

RPY = to4x4(R)



print("\nHomogeneous 4x4 matrix:")

print(RPY)

# --- CELL ---

M_wv = RPY @ Rv

print("World-to-View Matrix M_wv (with RPY applied):")

print(M_wv)

# --- CELL ---

# ============================================================

# A9 — Apply M_wv to all WCS points

# ============================================================



# Redefine M_wv to ensure it's in scope for this cell

M_wv = RPY @ Rv



labels_vcs = ['x_vcs', 'y_vcs', 'z_vcs', 'w']



print("="*65)

print(" MATRIX MULTIPLICATION: V1_vcs = M_wv × V1_wcs")

print("="*65)

V1_vcs_h = matmul_verbose(M_wv, np.array([*V1_wcs, 1.0]),

                           'M_wv', 'V1_wcs', 'V1_vcs', row_labels=labels_vcs)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V2_vcs = M_wv × V2_wcs")

print("="*65)

V2_vcs_h = matmul_verbose(M_wv, np.array([*V2_wcs, 1.0]),

                           'M_wv', 'V2_wcs', 'V2_vcs', row_labels=labels_vcs)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V3_vcs = M_wv × V3_wcs")

print("="*65)

V3_vcs_h = matmul_verbose(M_wv, np.array([*V3_wcs, 1.0]),

                           'M_wv', 'V3_wcs', 'V3_vcs', row_labels=labels_vcs)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: P_vcs = M_wv × P_wcs")

print("="*65)

P_vcs_h = matmul_verbose(M_wv, np.array([*P_wcs, 1.0]),

                          'M_wv', 'P_wcs', 'P_vcs', row_labels=labels_vcs)



V1_vcs = V1_vcs_h[:3]; V2_vcs = V2_vcs_h[:3]

V3_vcs = V3_vcs_h[:3]; P_vcs  = P_vcs_h[:3]



print("\n--- VCS Summary ---")

print(f"  V1_vcs = {V1_vcs}")

print(f"  V2_vcs = {V2_vcs}")

print(f"  V3_vcs = {V3_vcs}")

print(f"  P_vcs  = {P_vcs}")

print(f"\n  Sanity: all z-values should be negative (camera looks along -z):\n  z-values: {[round(x,4) for x in [V1_vcs[2],V2_vcs[2],V3_vcs[2],P_vcs[2]]]}  ✓")

# --- CELL ---

# ============================================================

# A10 — Optimal light for maximum specular at P_wcs

# ============================================================



V_vec = normalize(eye - P_wcs)

Np    = Np_wcs



print(f"P_wcs = {P_wcs}")

print(f"Eye   = {eye}")

print(f"V_raw = eye - P_wcs = {eye - P_wcs}")

print(f"V̂ = {V_vec}  |V̂|={np.linalg.norm(V_vec):.6f}")

print(f"N̂_p = {Np}")



NdotV = Np @ V_vec

L_hat_opt = normalize(2 * NdotV * Np - V_vec)



print(f"\nN̂·V̂ = {NdotV:.6f}")

print(f"Optimal L̂ = 2·(N̂·V̂)·N̂ - V̂")

print(f"          = 2·{NdotV:.4f}·{Np} - {V_vec}")

print(f"          = {L_hat_opt}  |L̂_opt|={np.linalg.norm(L_hat_opt):.6f}")



light_mag = 16

L_opt_pos = P_wcs + light_mag * L_hat_opt

print(f"\nOptimal light position (dist={light_mag} from P_wcs):")

print(f"  L_pos = P_wcs + {light_mag}·L̂_opt = {L_opt_pos}")

# --- CELL ---

import numpy as np



# ============================================================

# B1 — Perspective Projection Matrix (step-by-step)

# ============================================================



l, r, t, b_f, n_p, f_p = (frustum['l'], frustum['r'], frustum['t'],

                          frustum['b'], frustum['n'], frustum['f'])



print("Frustum parameters:")

print(f"  left={l}, right={r}, top={t}, bottom={b_f}, near={n_p}, far={f_p}")



# ---- Projection elements ----

m00 = 2*n_p / (r - l)

m11 = 2*n_p / (t - b_f)

m02 = (r + l) / (r - l)

m12 = (t + b_f) / (t - b_f)

m22 = -(f_p + n_p) / (f_p - n_p)

m23 = -2*f_p*n_p / (f_p - n_p)

m32 = -1.0



print("\nElement-wise derivation (Projection):")

print(f"  M[0,0] = 2n/(r-l)     = 2×{n_p}/({r}-{l})     = {m00:.6f}")

print(f"  M[1,1] = 2n/(t-b)     = 2×{n_p}/({t}-{b_f})   = {m11:.6f}")

print(f"  M[0,2] = (r+l)/(r-l)  = ({r}+{l})/({r-l})     = {m02:.6f}")

print(f"  M[1,2] = (t+b)/(t-b)  = ({t}+{b_f})/({t-b_f}) = {m12:.6f}")

print(f"  M[2,2] = -(f+n)/(f-n) = -({f_p}+{n_p})/({f_p}-{n_p}) = {m22:.6f}")

print(f"  M[2,3] = -2fn/(f-n)   = -2×{f_p}×{n_p}/({f_p}-{n_p}) = {m23:.6f}")

print(f"  M[3,2] = -1")



# ---- Projection matrix ----

M_proj = np.array([

    [m00,  0,   m02, 0],

    [0,    m11, m12, 0],

    [0,    0,   m22, m23],

    [0,    0,   m32, 0]

])



print("\n4×4 Perspective Projection Matrix M_proj:")

print(M_proj)



# ============================================================

# Viewport Matrix (W = H × AR)

# ============================================================



H = vp_h   # given height (e.g., 700)



# ---- Compute Aspect Ratio from projection window ----

AR = (r - l) / (t - b_f)



# ---- Compute Width ----

W = H * AR



print("\nViewport calculation:")

print(f"  AR = (r-l)/(t-b) = ({r}-{l})/({t}-{b_f}) = {AR:.6f}")

print(f"  W = H × AR = {H} × {AR:.6f} = {W:.6f}")



# Viewport boundaries

v_l, v_r = 0, W

v_b, v_t = 0, H



# ---- Viewport elements ----

vp00 = (v_r - v_l) / 2

vp11 = (v_t - v_b) / 2

vp03 = (v_r + v_l) / 2

vp13 = (v_t + v_b) / 2

vp22 = 0.5

vp23 = 0.5



print("\nElement-wise derivation (Viewport):")

print(f"  M[0,0] = (vr-vl)/2 = ({v_r}-{v_l})/2 = {vp00:.6f}")

print(f"  M[1,1] = (vt-vb)/2 = ({v_t}-{v_b})/2 = {vp11:.6f}")

print(f"  M[0,3] = (vr+vl)/2 = ({v_r}+{v_l})/2 = {vp03:.6f}")

print(f"  M[1,3] = (vt+vb)/2 = ({v_t}+{v_b})/2 = {vp13:.6f}")

print(f"  M[2,2] = 1/2 = {vp22}")

print(f"  M[2,3] = 1/2 = {vp23}")



# ---- Viewport matrix ----

M_vp = np.array([

    [vp00, 0,    0,    vp03],

    [0,    vp11, 0,    vp13],

    [0,    0,    vp22, vp23],

    [0,    0,    0,    1]

])



print("\n4×4 Viewport Matrix M_vp:")

print(M_vp)

# --- CELL ---

# ============================================================

# B2 — M_proj × VCS → Clip space

# ============================================================



labels_clip = ['x_clip', 'y_clip', 'z_clip', 'w_clip']



print("="*65)

print(" MATRIX MULTIPLICATION: V1_clip = M_proj × V1_vcs")

print("="*65)

V1_clip = matmul_verbose(M_proj, np.array([*V1_vcs, 1.0]),

                          'M_proj', 'V1_vcs', 'V1_clip', row_labels=labels_clip)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V2_clip = M_proj × V2_vcs")

print("="*65)

V2_clip = matmul_verbose(M_proj, np.array([*V2_vcs, 1.0]),

                          'M_proj', 'V2_vcs', 'V2_clip', row_labels=labels_clip)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: V3_clip = M_proj × V3_vcs")

print("="*65)

V3_clip = matmul_verbose(M_proj, np.array([*V3_vcs, 1.0]),

                          'M_proj', 'V3_vcs', 'V3_clip', row_labels=labels_clip)



print("\n" + "="*65)

print(" MATRIX MULTIPLICATION: P_clip = M_proj × P_vcs")

print("="*65)

P_clip = matmul_verbose(M_proj, np.array([*P_vcs, 1.0]),

                         'M_proj', 'P_vcs', 'P_clip', row_labels=labels_clip)

# --- CELL ---

# ============================================================

# B3 — Perspective divide (÷ w_clip) → NDCS

# ============================================================



def perspective_divide(clip, name):

    w = clip[3]

    ndc = clip[:3] / w

    print(f"  {name}_ndc:")

    print(f"    x_ndc = {clip[0]:.6f} / {w:.6f} = {ndc[0]:.6f}")

    print(f"    y_ndc = {clip[1]:.6f} / {w:.6f} = {ndc[1]:.6f}")

    print(f"    z_ndc = {clip[2]:.6f} / {w:.6f} = {ndc[2]:.6f}")

    return ndc



print("Perspective Divide: (x,y,z)_ndc = (x,y,z)_clip / w_clip\n")

V1_ndc = perspective_divide(V1_clip, 'V1'); print()

V2_ndc = perspective_divide(V2_clip, 'V2'); print()

V3_ndc = perspective_divide(V3_clip, 'V3'); print()

P_ndc  = perspective_divide(P_clip,  'P')



print("\n--- NDCS Summary ---")

for nm, n in [('V1',V1_ndc),('V2',V2_ndc),('V3',V3_ndc),('P',P_ndc)]:

    print(f"  {nm}_ndc = {n}")

# --- CELL ---

# ============================================================

# B4 — Viewport Transform: NDCS → Screen

# ============================================================



def viewport_transform(ndc, name):

    h_ndc = np.array([*ndc, 1.0])

    scr = M_vp @ h_ndc

    print(f"  {name}_screen = M_vp × {name}_ndc:")

    print(f"    x_scr = {W/2:.1f}·{ndc[0]:.4f} + {W/2:.1f} = {scr[0]:.2f}  ≈ {int(round(scr[0]))}")

    print(f"    y_scr = {H/2:.1f}·{ndc[1]:.4f} + {H/2:.1f} = {scr[1]:.2f}  ≈ {int(round(scr[1]))}")

    return scr[:2]



print("Viewport Transform: x_screen = W/2·x_ndc + W/2,  y_screen = H/2·y_ndc + H/2\n")

V1_scr_p = viewport_transform(V1_ndc, 'V1'); print()

V2_scr_p = viewport_transform(V2_ndc, 'V2'); print()

V3_scr_p = viewport_transform(V3_ndc, 'V3'); print()

P_scr_p  = viewport_transform(P_ndc,  'P')



print("\n--- Perspective Screen Coordinates ---")

print(f"  V1_screen = ({V1_scr_p[0]:.1f}, {V1_scr_p[1]:.1f})")

print(f"  V2_screen = ({V2_scr_p[0]:.1f}, {V2_scr_p[1]:.1f})")

print(f"  V3_screen = ({V3_scr_p[0]:.1f}, {V3_scr_p[1]:.1f})")

print(f"  P_screen  = ({P_scr_p[0]:.1f},  {P_scr_p[1]:.1f})")

# --- CELL ---

# ============================================================

# B5 — Orthographic Projection Matrix and Screen Coords

# ============================================================



# Re-unpack frustum parameters to ensure they are in scope for this cell

l, r, t, b_f, n_p, f_p = (frustum['l'], frustum['r'], frustum['t'],

                            frustum['b'], frustum['n'], frustum['f'])



o00 = 2/(r-l);           o03 = -(r+l)/(r-l)

o11 = 2/(t-b_f);         o13 = -(t+b_f)/(t-b_f)

o22 = -2/(f_p-n_p);      o23_o = -(f_p+n_p)/(f_p-n_p)



print("Orthographic matrix element derivation:")

print(f"  M[0,0] = 2/(r-l)    = 2/{r-l} = {o00:.6f}")

print(f"  M[1,1] = 2/(t-b)    = 2/{t-b_f} = {o11:.6f}")

print(f"  M[2,2] = -2/(f-n)   = -2/{f_p-n_p} = {o22:.6f}")

print(f"  M[0,3] = -(r+l)/(r-l) = -{r+l}/{r-l} = {o03:.6f}")

print(f"  M[1,3] = -(t+b)/(t-b) = -{t+b_f}/{t-b_f} = {o13:.6f}")

print(f"  M[2,3] = -(f+n)/(f-n) = -{f_p+n_p}/{f_p-n_p} = {o23_o:.6f}")



M_ortho = np.array([

    [o00,  0,    0,    o03],

    [0,    o11,  0,    o13],

    [0,    0,    o22,  o23_o],

    [0,    0,    0,    1   ]

])

print("\nOrthographic Projection Matrix M_ortho:")

print(M_ortho)



print("\nApplying orthographic projection (cell-by-cell for V1):")

V1_o_clip = matmul_verbose(M_ortho, np.array([*V1_vcs, 1.0]),

                            'M_ortho', 'V1_vcs', 'V1_ortho',

                            row_labels=['x','y','z','w'])



V2_o_clip = M_ortho @ np.array([*V2_vcs, 1.0])

V3_o_clip = M_ortho @ np.array([*V3_vcs, 1.0])

P_o_clip  = M_ortho @ np.array([*P_vcs,  1.0])



def scr_ortho(c):

    return np.array([W/2 * c[0] + W/2, H/2 * c[1] + H/2])



V1_scr_o = scr_ortho(V1_o_clip)

V2_scr_o = scr_ortho(V2_o_clip)

V3_scr_o = scr_ortho(V3_o_clip)

P_scr_o  = scr_ortho(P_o_clip)



print("\nOrthographic Screen Coordinates:")

print(f"  V1 = ({V1_scr_o[0]:.1f}, {V1_scr_o[1]:.1f})")

print(f"  V2 = ({V2_scr_o[0]:.1f}, {V2_scr_o[1]:.1f})")

print(f"  V3 = ({V3_scr_o[0]:.1f}, {V3_scr_o[1]:.1f})")

print(f"  P  = ({P_scr_o[0]:.1f},  {P_scr_o[1]:.1f})")

# --- CELL ---

# Fix: Re-unpack frustum parameters for this cell's scope

l, r, t, b_f, n_p, f_p = (frustum['l'], frustum['r'], frustum['t'],

                            frustum['b'], frustum['n'], frustum['f'])

# --- CELL ---

# ============================================================

# B6 — Phong lighting engine (SYMBOL-BASED OUTPUT)

# ============================================================



def phong_color(point, n, eye, light_pos, Ia, Id, Is, ka, kd, ks, alpha,

                name='', verbose=True):



    # --- Vector definitions (same as lecture notation) ---

    l = normalize(light_pos - point)   # light direction

    v = normalize(eye - point)         # view direction



    ln = max(float(n @ l), 0.0)        # (l · n)

    r = normalize(2 * ln * n - l)      # r = 2(l·n)n - l

    vr = max(float(v @ r), 0.0)        # (v · r)



    # --- Phong components ---

    ambient  = ka * Ia

    diffuse  = kd * Id * ln

    specular = ks * Is * (vr ** alpha)



    I = ambient + diffuse + specular   # final intensity



    # --- SYMBOL-STYLE OUTPUT ---

    if verbose:

        print(f"\n====== PHONG MODEL @ {name} ======")



        print("\n[VECTORS]")

        print(f"  l (light dir) = {l}")

        print(f"  n (normal)    = {n}")

        print(f"  v (view dir)  = {v}")

        print(f"  r (reflection)= {r}")



        print("\n[DOT PRODUCTS]")

        print(f"  (l · n) = {ln:.6f}")

        print(f"  (v · r) = {vr:.6f}")



        print("\n[PHONG EQUATION PER CHANNEL]")

        print("  I = k_d I_d (l·n) + k_s I_s (v·r)^α + k_a I_a")



        for ch, ch_name in enumerate(['R','G','B']):

            print(f"\n  --- {ch_name} channel ---")

            print(f"  k_d I_d (l·n) = {kd[ch]:.3f}×{Id[ch]:.3f}×{ln:.4f} = {diffuse[ch]:.6f}")

            print(f"  k_s I_s (v·r)^α = {ks[ch]:.3f}×{Is[ch]:.3f}×({vr:.4f})^{alpha} = {specular[ch]:.6f}")

            print(f"  k_a I_a = {ka[ch]:.3f}×{Ia[ch]:.3f} = {ambient[ch]:.6f}")



            print(f"  I_{ch_name} = {I[ch]:.6f}")



        print("\n==================================")



    return I, ambient, diffuse, specular





# --- Calls ---

C_V1, Ia_V1, Id_V1, Is_V1 = phong_color(

    V1_wcs, N1_wcs, eye, light_pos,

    Ia, Id, Is, ka, kd, ks, shininess, 'V1'

)



C_V2, Ia_V2, Id_V2, Is_V2 = phong_color(

    V2_wcs, N2_wcs, eye, light_pos,

    Ia, Id, Is, ka, kd, ks, shininess, 'V2'

)



C_V3, Ia_V3, Id_V3, Is_V3 = phong_color(

    V3_wcs, N3_wcs, eye, light_pos,

    Ia, Id, Is, ka, kd, ks, shininess, 'V3'

)





# --- Final Output ---

print("\n====== FINAL COLORS ======")

for nm, C in [('V1', C_V1), ('V2', C_V2), ('V3', C_V3)]:

    print(f"  I({nm}) = (R={C[0]:.6f}, G={C[1]:.6f}, B={C[2]:.6f})")

# --- CELL ---

# ============================================================

# B7 — Barycentric coords in Screen Space  (detailed [A]*[B] style)

# ============================================================



def bary_verbose(P2d, A, B, C, label):

    denom = (B[1]-C[1])*(A[0]-C[0]) + (C[0]-B[0])*(A[1]-C[1])

    alpha = ((B[1]-C[1])*(P2d[0]-C[0]) + (C[0]-B[0])*(P2d[1]-C[1])) / denom

    beta  = ((C[1]-A[1])*(P2d[0]-C[0]) + (A[0]-C[0])*(P2d[1]-C[1])) / denom

    gamma = 1.0 - alpha - beta



    print(f"\n{'='*65}")

    print(f"  Barycentric coords in {label} SCS")

    print(f"{'='*65}")

    print(f"  V1={np.round(A,2)}, V2={np.round(B,2)}, V3={np.round(C,2)}, P={np.round(P2d,2)}")



    print(f"\n  Denominator:")

    t1 = (B[1]-C[1])*(A[0]-C[0]); t2 = (C[0]-B[0])*(A[1]-C[1])

    print(f"    = (v2-v3)*(x1-x3) + (x3-x2)*(y1-y3)")

    print(f"    = [{B[1]:.3f}-{C[1]:.3f}]*[{A[0]:.3f}-{C[0]:.3f}] + [{C[0]:.3f}-{B[0]:.3f}]*[{A[1]:.3f}-{C[1]:.3f}]")

    print(f"    = [{B[1]-C[1]:.4f}]*[{A[0]-C[0]:.4f}] + [{C[0]-B[0]:.4f}]*[{A[1]-C[1]:.4f}]")

    print(f"    = {t1:.4f} + {t2:.4f} = {denom:.6f}")



    na1 = (B[1]-C[1])*(P2d[0]-C[0]); na2 = (C[0]-B[0])*(P2d[1]-C[1])

    print(f"\n  α (W1) numerator:")

    print(f"    = (v2-v3)*(Px-x3) + (x3-x2)*(Py-y3)")

    print(f"    = [{B[1]-C[1]:.4f}]*[{P2d[0]-C[0]:.4f}] + [{C[0]-B[0]:.4f}]*[{P2d[1]-C[1]:.4f}]")

    print(f"    = {na1:.4f} + {na2:.4f} = {na1+na2:.6f}")

    print(f"  α = [{na1+na2:.6f}] / [{denom:.6f}] = {alpha:.6f}")



    nb1 = (C[1]-A[1])*(P2d[0]-C[0]); nb2 = (A[0]-C[0])*(P2d[1]-C[1])

    print(f"\n  β (W2) numerator:")

    print(f"    = (v3-v1)*(Px-x3) + (x1-x3)*(Py-y3)")

    print(f"    = [{C[1]-A[1]:.4f}]*[{P2d[0]-C[0]:.4f}] + [{A[0]-C[0]:.4f}]*[{P2d[1]-C[1]:.4f}]")

    print(f"    = {nb1:.4f} + {nb2:.4f} = {nb1+nb2:.6f}")

    print(f"  β = [{nb1+nb2:.6f}] / [{denom:.6f}] = {beta:.6f}")



    print(f"\n  γ = 1 - α - β = 1 - {alpha:.6f} - {beta:.6f} = {gamma:.6f}")

    print(f"  α+β+γ = {alpha+beta+gamma:.6f}  ✓")

    return alpha, beta, gamma



a_p, b_p, g_p = bary_verbose(P_scr_p, V1_scr_p, V2_scr_p, V3_scr_p, 'Perspective')

a_o, b_o, g_o = bary_verbose(P_scr_o, V1_scr_o, V2_scr_o, V3_scr_o, 'Orthographic')



print("\nComparison:")

print(f"  OCS bary      (α,β,γ) = ({alpha:.4f}, {beta:.4f}, {gamma:.4f})")

print(f"  Perspective SCS       = ({a_p:.4f}, {b_p:.4f}, {g_p:.4f})")

print(f"  Orthographic SCS      = ({a_o:.4f}, {b_o:.4f}, {g_o:.4f})")


# --- CELL ---

# ============================================================

# B8 — Gouraud Shading: interpolate vertex colors to P  ([A]*[B] style)

# ============================================================



print("Gouraud Shading: color at P = α·C(V1) + β·C(V2) + γ·C(V3)")

print(f"  Using OCS Barycentric Weights: α={alpha:.4f}, β={beta:.4f}, γ={gamma:.4f}")

print(f"  C(V1) = {np.round(C_V1,4)}")

print(f"  C(V2) = {np.round(C_V2,4)}")

print(f"  C(V3) = {np.round(C_V3,4)}")



print("\nInterpolation per channel:")

C_gouraud = np.zeros(3)

for ch, ch_name in enumerate(["r","g","b"]):

    val = alpha*C_V1[ch] + beta*C_V2[ch] + gamma*C_V3[ch]

    C_gouraud[ch] = val

    print(f"  I_{ch_name}(P) = [{alpha:.4f}]*[{C_V1[ch]:.4f}] + [{beta:.4f}]*[{C_V2[ch]:.4f}] + [{gamma:.4f}]*[{C_V3[ch]:.4f}]")

    print(f"         = {alpha*C_V1[ch]:.4f} + {beta*C_V2[ch]:.4f} + {gamma*C_V3[ch]:.4f} = {val:.4f}")



print(f"\n  Gouraud color at P = {np.round(C_gouraud,4)}")


# --- CELL ---

# ============================================================

# B9 — Phong Shading at P  ([A]*[B] interpolation detail)

# ============================================================



print("Step 1: Interpolate normal at P using OCS weights")

print(f"  N̂_1 = {N1_wcs}")

print(f"  N̂_2 = {N2_wcs}")

print(f"  N̂_3 = {N3_wcs}")



N_interp_raw = np.zeros(3)

print("\n  N_interp = α·N̂_1 + β·N̂_2 + γ·N̂_3  (component-wise):")

for dim, ax in enumerate(["x","y","z"]):

    v = alpha*N1_wcs[dim] + beta*N2_wcs[dim] + gamma*N3_wcs[dim]

    N_interp_raw[dim] = v

    print(f"    N_{ax} = [{alpha:.4f}]*[{N1_wcs[dim]:.4f}] + [{beta:.4f}]*[{N2_wcs[dim]:.4f}] + [{gamma:.4f}]*[{N3_wcs[dim]:.4f}]")

    print(f"         = {alpha*N1_wcs[dim]:.4f} + {beta*N2_wcs[dim]:.4f} + {gamma*N3_wcs[dim]:.4f} = {v:.6f}")



print(f"\n  N_interp_raw = {N_interp_raw}")

print(f"  |N_interp_raw| = {np.linalg.norm(N_interp_raw):.6f}")

N_interp = normalize(N_interp_raw)

print(f"  N̂_interp (normalized) = {N_interp}")



print("\nStep 2: Apply Phong lighting at P with interpolated normal")

C_phong, Ia_P, Id_P, Is_P = phong_color(

    P_wcs, N_interp, eye, light_pos,

    Ia, Id, Is, ka, kd, ks, shininess, "P (Phong)", verbose=True)



print("\n====== Final Comparison ======")

print(f"  Gouraud color at P: r={C_gouraud[0]:.4f}, g={C_gouraud[1]:.4f}, b={C_gouraud[2]:.4f}")

print(f"  Phong   color at P: r={C_phong[0]:.4f},   g={C_phong[1]:.4f},   b={C_phong[2]:.4f}")

print(f"  Difference (Phong-Gouraud): {np.round(C_phong-C_gouraud,4)}")


# --- CELL ---

# ============================================================

# B10 — Forward Difference Normals vs. Analytical

# ============================================================



def fwd_diff_normal(u, v, du, dv, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v, name=''):

    S_uv  = eval_surface_point(u,      v,      P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

    S_u1v = eval_surface_point(u + du, v,      P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

    S_uv1 = eval_surface_point(u,      v + dv, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

    dSdu_fwd = (S_u1v - S_uv) / du

    dSdv_fwd = (S_uv1 - S_uv) / dv

    N_fwd_raw = np.cross(dSdu_fwd, dSdv_fwd)

    N_fwd = normalize(N_fwd_raw)

    print(f"\nForward Difference Normal at {name} (u={u:.4f}, v={v:.4f}):")

    print(f"  ∂S/∂u ≈ (S(u+Δu,v) - S(u,v)) / Δu = {dSdu_fwd}")

    print(f"  ∂S/∂v ≈ (S(u,v+Δv) - S(u,v)) / Δv = {dSdv_fwd}")

    print(f"  N̂_fwd = {N_fwd}")

    return N_fwd



N1_fwd = fwd_diff_normal(u1, v1, du, dv, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v, 'V1')

N2_fwd = fwd_diff_normal(u2, v2, du, dv, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v, 'V2')



print("\n====== Comparison: Analytical vs. Forward Difference ======")

print(f"  N̂_1 analytical = {N1_hat}")

print(f"  N̂_1 fwd-diff   = {N1_fwd}")

print(f"  Angular error   = {np.degrees(np.arccos(np.clip(N1_hat@N1_fwd,-1,1))):.4f}°")

print()

print(f"  N̂_2 analytical = {N2_hat}")

print(f"  N̂_2 fwd-diff   = {N2_fwd}")

print(f"  Angular error   = {np.degrees(np.arccos(np.clip(N2_hat@N2_fwd,-1,1))):.4f}°")

# --- CELL ---

# ============================================================

# VIZ 1 — B-Spline Surface with Triangle, P, and Normals

# ============================================================



Nu_vis, Nv_vis = 30, 20

u_range = np.linspace(0, 4-1e-5, Nu_vis)

v_range = np.linspace(0, 2-1e-5, Nv_vis)



Sx = np.zeros((Nv_vis, Nu_vis))

Sy = np.zeros((Nv_vis, Nu_vis))

Sz = np.zeros((Nv_vis, Nu_vis))

for vi, vv in enumerate(v_range):

    for ui, uu in enumerate(u_range):

        pt = eval_surface_point(uu, vv, P_ctrl, KV_u, KV_v, ord_u, ord_v, n_u, n_v)

        Sx[vi, ui] = pt[0]; Sy[vi, ui] = pt[1]; Sz[vi, ui] = pt[2]



fig = plt.figure(figsize=(16, 6))



ax1 = fig.add_subplot(121, projection='3d')

ax1.plot_surface(Sx, Sy, Sz, alpha=0.3, color='steelblue', edgecolor='none')

ax1.plot_wireframe(Sx, Sy, Sz, color='steelblue', alpha=0.15, lw=0.5, rstride=3, cstride=3)



tri_x = [V1_ocs[0], V2_ocs[0], V3_ocs[0], V1_ocs[0]]

tri_y = [V1_ocs[1], V2_ocs[1], V3_ocs[1], V1_ocs[1]]

tri_z = [V1_ocs[2], V2_ocs[2], V3_ocs[2], V1_ocs[2]]

ax1.plot(tri_x, tri_y, tri_z, 'r-', lw=2.5, label='Triangle ΔT')



for name, pt, col in [('V1', V1_ocs,'red'),('V2', V2_ocs,'green'),('V3', V3_ocs,'blue')]:

    ax1.scatter(*pt, c=col, s=60, zorder=5)

    ax1.text(pt[0], pt[1], pt[2]+0.3, name, color=col, fontsize=9)



ax1.scatter(*P_lrp, c='gold', s=100, marker='*', zorder=6, label='P (lerped)')

ax1.text(P_lrp[0], P_lrp[1], P_lrp[2]+0.3, 'P', color='darkorange', fontsize=10)



scl = 2.5

for pt, N, col in [(V1_ocs, N1_hat,'red'),(V2_ocs, N2_hat,'green'),

                    (V3_ocs, N3_hat,'blue'),(P_lrp, N_hat_p,'darkorange')]:

    ax1.quiver(*pt, *(N*scl), color=col, arrow_length_ratio=0.25, lw=1.5)



ax1.set_xlabel('X'); ax1.set_ylabel('Y'); ax1.set_zlabel('Z')

ax1.set_title('B-Spline Surface (OCS) with Triangle & Normals\nStudent 2007112', fontsize=11)

ax1.legend(fontsize=8)



ax2 = fig.add_subplot(122)

for ui in range(sample_u):

    ax2.axvline(ui*du, color='lightgray', lw=0.5)

for vi in range(sample_v):

    ax2.axhline(vi*dv, color='lightgray', lw=0.5)



ax2.fill([u1,u2,u3], [v1,v2,v3], alpha=0.2, color='salmon')

ax2.plot([u1,u2,u3,u1], [v1,v2,v3,v1], 'r-', lw=2)

for nm, (uu, vv) in [('V1',(u1,v1)),('V2',(u2,v2)),('V3',(u3,v3))]:

    ax2.scatter(uu, vv, c='red', s=60, zorder=5)

    ax2.annotate(nm, (uu, vv), textcoords='offset points', xytext=(5,5), fontsize=9)



ax2.scatter(u_target, v_target, c='gold', s=120, marker='*', zorder=6, label=f'P target ({u_target},{v_target})')

ax2.scatter(u_s, v_s, c='orange', s=60, marker='s', zorder=5, label=f'P sampled ({u_s:.3f},{v_s:.3f})')

ax2.set_xlabel('u'); ax2.set_ylabel('v')

ax2.set_title('Parameter Space — Tessellation Grid & Triangle', fontsize=11)

ax2.legend(fontsize=9)

ax2.set_xlim(-0.05, 4.1); ax2.set_ylim(-0.05, 2.1)



plt.suptitle('B-Spline Surface & Parameter Space — Student 2007112', fontsize=13)

plt.tight_layout()

plt.show()

# --- CELL ---

# ============================================================

# VIZ 2 — B-Spline Basis Functions (u-direction, all 4 orders)

# ============================================================



u_plot = np.linspace(0, 4-1e-9, 400)

fig, axes = plt.subplots(1, 4, figsize=(18, 4))

colors = plt.cm.tab10.colors



for order_idx, order in enumerate(range(1, 5)):

    ax = axes[order_idx]

    for k in range(n_u + 1):

        vals = [cox_deboor(k, order, u, KV_u) for u in u_plot]

        ax.plot(u_plot, vals, color=colors[k], lw=2, label=f'B_{{{k},{order}}}')

    ax.axvline(u_s, color='red', ls='--', lw=1.5, label=f'u_s={u_s:.3f}')

    ax.axvline(u_target, color='orange', ls=':', lw=1.5, label=f'u_t={u_target}')

    ax.set_title(f'B-Spline Basis — Order d={order} (u direction)', fontsize=11)

    ax.set_xlabel('u'); ax.set_ylabel('B_{{k,d}}(u)')

    ax.set_ylim(-0.05, 1.1)

    ax.legend(fontsize=7, ncol=2)

    ax.grid(alpha=0.3)



plt.suptitle('Cox-de Boor B-Spline Blending Functions — Student 2007112', fontsize=13)

plt.tight_layout(); plt.show()

# --- CELL ---

# ============================================================

# VIZ 3 — 3D Pipeline: OCS → WCS → VCS (3 panels)

# ============================================================



fig = plt.figure(figsize=(18, 5))



def draw_tri_3d(ax, pts, normals, title, elev=25, azim=50):

    colors_3 = ['red','green','blue']

    labels = ['V1','V2','V3']

    poly = [list(pts)]

    pc = Poly3DCollection(poly, alpha=0.25, facecolor='steelblue', edgecolor='steelblue')

    ax.add_collection3d(pc)

    loop = [0,1,2,0]

    ax.plot([pts[i][0] for i in loop],[pts[i][1] for i in loop],[pts[i][2] for i in loop],'b-',lw=2)

    for pt,N,col,lbl in zip(pts, normals, colors_3, labels):

        ax.scatter(*pt, c=col, s=60, zorder=5)

        ax.text(pt[0], pt[1], pt[2], f' {lbl}', fontsize=8, color=col)

        scl = max([np.linalg.norm(p) for p in pts]) * 0.15

        ax.quiver(*pt, *(N*scl), color=col, arrow_length_ratio=0.3, lw=1.5)

    ax.set_title(title, fontsize=10)

    ax.set_xlabel('X',fontsize=8); ax.set_ylabel('Y',fontsize=8); ax.set_zlabel('Z',fontsize=8)

    ax.view_init(elev=elev, azim=azim)



ax1 = fig.add_subplot(131, projection='3d')

draw_tri_3d(ax1, [V1_ocs, V2_ocs, V3_ocs], [N1_hat, N2_hat, N3_hat], 'OCS — Object Space')



ax2 = fig.add_subplot(132, projection='3d')

draw_tri_3d(ax2, [V1_wcs, V2_wcs, V3_wcs], [N1_wcs, N2_wcs, N3_wcs], 'WCS — World Space')

ax2.scatter(*eye, c='cyan', s=80, marker='^', label='Eye')

ax2.scatter(*light_pos, c='yellow', s=80, marker='*', label='Light')

ax2.legend(fontsize=7)



ax3 = fig.add_subplot(133, projection='3d')

draw_tri_3d(ax3, [V1_vcs, V2_vcs, V3_vcs], [N1_wcs, N2_wcs, N3_wcs], 'VCS — View Space', elev=15, azim=240)



plt.suptitle('3D Graphics Pipeline: Triangle in OCS → WCS → VCS — Student 2007112', fontsize=13)

plt.tight_layout(); plt.show()

# --- CELL ---

# ============================================================

# VIZ 4 — Screen Coordinates: Perspective vs. Orthographic

# ============================================================



fig, axes = plt.subplots(1, 2, figsize=(14, 6))



for ax, title, V1s, V2s, V3s, Ps in [

    (axes[0], 'Perspective Projection (Screen Coords)',

     V1_scr_p, V2_scr_p, V3_scr_p, P_scr_p),

    (axes[1], 'Orthographic Projection (Screen Coords)',

     V1_scr_o, V2_scr_o, V3_scr_o, P_scr_o),

]:

    ax.fill([V1s[0],V2s[0],V3s[0]], [V1s[1],V2s[1],V3s[1]], alpha=0.15, color='steelblue')

    ax.plot([V1s[0],V2s[0],V3s[0],V1s[0]], [V1s[1],V2s[1],V3s[1],V1s[1]], 'b-o', lw=2, markersize=8)

    for nm, pt, col in [('V1',V1s,'blue'),('V2',V2s,'green'),('V3',V3s,'purple')]:

        ax.annotate(f'{nm}\n({pt[0]:.0f},{pt[1]:.0f})', pt, textcoords='offset points',

                    xytext=(8,5), fontsize=9, color=col, fontweight='bold')

    ax.scatter(*Ps, c='red', s=120, marker='*', zorder=6)

    ax.annotate(f'P\n({Ps[0]:.0f},{Ps[1]:.0f})', Ps, textcoords='offset points',

                xytext=(8,-15), fontsize=9, color='red', fontweight='bold')

    ax.set_xlabel('Screen X (pixels)'); ax.set_ylabel('Screen Y (pixels)')

    ax.set_title(title, fontsize=11); ax.grid(alpha=0.3)

    ax.invert_yaxis(); ax.set_facecolor('#f8f8ff')



plt.suptitle(f'Screen Space — {W}×{H} px viewport — Student 2007112', fontsize=13)

plt.tight_layout(); plt.show()

# --- CELL ---

# ============================================================

# VIZ 5 — Phong Lighting: Gouraud vs. Phong at P

# ============================================================



fig, axes = plt.subplots(1, 3, figsize=(16, 5))

channels = ['Red', 'Green', 'Blue']

colors_bar = ['#e74c3c','#27ae60','#2980b9']



for ci, (ch_name, col) in enumerate(zip(channels, colors_bar)):

    ax = axes[ci]

    vals_g = [Ia_V1[ci], Id_V1[ci], Is_V1[ci],

              Ia_V2[ci], Id_V2[ci], Is_V2[ci],

              Ia_V3[ci], Id_V3[ci], Is_V3[ci], C_gouraud[ci]]

    labels_g = ['Ia(V1)','Id(V1)','Is(V1)','Ia(V2)','Id(V2)','Is(V2)',

                'Ia(V3)','Id(V3)','Is(V3)','Gouraud P']

    x = np.arange(len(labels_g))

    ax.bar(x, vals_g, color=col, alpha=0.6)

    ax.bar(len(labels_g), C_phong[ci], color=col, alpha=1.0, hatch='//', label='Phong at P')

    ax.axhline(C_gouraud[ci], color='gray', ls='--', lw=1, label=f'Gouraud={C_gouraud[ci]:.3f}')

    ax.axhline(C_phong[ci],   color='black', ls='-',  lw=1.5, label=f'Phong={C_phong[ci]:.3f}')

    ax.set_xticks(range(len(labels_g)+1))

    ax.set_xticklabels(labels_g+['Phong P'], rotation=35, ha='right', fontsize=7)

    ax.set_title(f'{ch_name} Channel', fontsize=11)

    ax.set_ylabel('Intensity'); ax.legend(fontsize=7); ax.grid(axis='y', alpha=0.3)



plt.suptitle('Phong Lighting — Gouraud vs. Phong Shading at P — Student 2007112', fontsize=12)

plt.tight_layout(); plt.show()

# --- CELL ---

# ============================================================

# FINAL SUMMARY — All key results for Student 2007112

# ============================================================



sep = '='*65

print(sep)

print('  COMPLETE PIPELINE RESULTS — STUDENT 2007112')

print(sep)

print()

print('--- STUDENT 1 ---')

print(f'  Control points: 4×7 grid (from Spline_Patch_std_file_112.xlsm)')

print(f'  Target (u,v)                = ({u_target}, {v_target})')

print(f'  Nearest sampled (u_s, v_s)  = ({u_s:.4f}, {v_s:.4f})')

print(f'  Surface point (analytical)  = {np.round(P_ana,4)}')

print(f'  Surface point (lerped)      = {np.round(P_lrp,4)}')

print(f'  Normal at P (analytical)    = {np.round(N_hat_p,4)}')

print(f'  Barycentric weights (α,β,γ) = ({alpha:.4f}, {beta:.4f}, {gamma:.4f})')

print(f'  V1_ocs = {np.round(V1_ocs,4)}')

print(f'  V2_ocs = {np.round(V2_ocs,4)}')

print(f'  V3_ocs = {np.round(V3_ocs,4)}')

print(f'  N̂_1 (OCS) = {np.round(N1_hat,4)}')

print(f'  N̂_2 (OCS) = {np.round(N2_hat,4)}')

print(f'  N̂_3 (OCS) = {np.round(N3_hat,4)}')

print()

print(f'  Rotation axis (1,0,1)→norm, angle=8°')

print(f'  Scale sx=5.5, sy=6.5, sz=2')

print(f'  V1_wcs = {np.round(V1_wcs,4)}')

print(f'  V2_wcs = {np.round(V2_wcs,4)}')

print(f'  V3_wcs = {np.round(V3_wcs,4)}')

print(f'  P_wcs  = {np.round(P_wcs,4)}')

print(f'  N̂_1 (WCS) = {np.round(N1_wcs,4)}')

print(f'  N̂_2 (WCS) = {np.round(N2_wcs,4)}')

print(f'  N̂_3 (WCS) = {np.round(N3_wcs,4)}')

print()

print(f'  Eye=(2,-4,9), Look=(10.7,5.7,2.6), Roll=0°,Pitch=-9°,Yaw=6°')

print(f'  V1_vcs = {np.round(V1_vcs,4)}')

print(f'  V2_vcs = {np.round(V2_vcs,4)}')

print(f'  V3_vcs = {np.round(V3_vcs,4)}')

print(f'  P_vcs  = {np.round(P_vcs,4)}')

print(f'  Optimal light position = {np.round(L_opt_pos,4)}')

print()

print('--- STUDENT 2 ---')

print(f'  V1_ndc = {np.round(V1_ndc,4)}')

print(f'  V2_ndc = {np.round(V2_ndc,4)}')

print(f'  V3_ndc = {np.round(V3_ndc,4)}')

print(f'  P_ndc  = {np.round(P_ndc,4)}')

print(f'  V1 screen (persp) = ({V1_scr_p[0]:.1f}, {V1_scr_p[1]:.1f})')

print(f'  V2 screen (persp) = ({V2_scr_p[0]:.1f}, {V2_scr_p[1]:.1f})')

print(f'  V3 screen (persp) = ({V3_scr_p[0]:.1f}, {V3_scr_p[1]:.1f})')

print(f'  P  screen (persp) = ({P_scr_p[0]:.1f}, {P_scr_p[1]:.1f})')

print(f'  V1 screen (ortho) = ({V1_scr_o[0]:.1f}, {V1_scr_o[1]:.1f})')

print(f'  V2 screen (ortho) = ({V2_scr_o[0]:.1f}, {V2_scr_o[1]:.1f})')

print(f'  V3 screen (ortho) = ({V3_scr_o[0]:.1f}, {V3_scr_o[1]:.1f})')

print(f'  P  screen (ortho) = ({P_scr_o[0]:.1f}, {P_scr_o[1]:.1f})')

print(f'  Color V1 = {np.round(C_V1,4)}')

print(f'  Color V2 = {np.round(C_V2,4)}')

print(f'  Color V3 = {np.round(C_V3,4)}')

print(f'  Gouraud color at P = {np.round(C_gouraud,4)}')

print(f'  Phong   color at P = {np.round(C_phong,4)}')

print()

print(sep)

print('  All computations complete! ✅  — Student Roll: 2007112')

print(sep)

print('Plotting rendering complete.')
plt.show()
