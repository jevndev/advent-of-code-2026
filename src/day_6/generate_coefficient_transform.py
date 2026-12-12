import sympy as sp

def main():
    ux,uy,vx,vy,wx,wy = sp.symbols("u.x u.y v.x v.y w.x w.y")
    upx, vpx, wpx, upy, vpy, wpy = sp.symbols("up.x vp.x wp.x up.y vp.y wp.y")

    F = sp.Matrix(
        [
            [ux, uy, 1,  0,  0, 0],
            [vx, vy, 1,  0,  0, 0],
            [wx, wy, 1,  0,  0, 0],
            [ 0,  0, 0, ux, uy, 1],
            [ 0,  0, 0, vx, vy, 1],
            [ 0,  0, 0, wx, wy, 1],
        ]
    )

    L = sp.Matrix([
        [upx],
        [vpx],
        [wpx],
        [upy],
        [vpy],
        [wpy]
    ])

    transform_coefficients = sp.simplify(F.inv() * L)

    for row, letter in zip(transform_coefficients, ["A", "B", "C", "D", "E", "F"]):
        print(f"const auto {letter} = {row};")

if __name__ == "__main__":
    main()
