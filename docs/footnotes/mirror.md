# Planar Mirror Reflection in 3D Space

## 1. Plane Definition
Start with the general linear equation of a plane in 3D Cartesian coordinates:

$$N_x x + N_y y + N_z z + d = 0$$

Assume the normal vector $\mathbf{N} = \begin{bmatrix} N_x \\ N_y \\ N_z \end{bmatrix}$ is **normalized** ($\|\mathbf{N}\| = 1$, so $\mathbf{N} \cdot \mathbf{N} = 1$). Grouping the coordinates into a position vector $\mathbf{X} = \begin{bmatrix} x \\ y \\ z \end{bmatrix}$, the plane equation becomes:

$$\mathbf{N} \cdot \mathbf{X} + d = 0$$

For any known point $\mathbf{P}$ lying on the plane ($\mathbf{N} \cdot \mathbf{P} + d = 0$), the signed distance offset $d$ from the origin is:

$$d = -(\mathbf{N} \cdot \mathbf{P})$$

---

## 2. General Point Reflection
For any point $\mathbf{F}$ in 3D space, we first measure how far $\mathbf{F}$ sits from the plane along the unit normal $\mathbf{N}$. This gives the **signed perpendicular distance** $s$:

$$s = \mathbf{F} \cdot \mathbf{N} + d$$

* $s > 0$: $\mathbf{F}$ is in front of the plane (same side as $\mathbf{N}$).
* $s = 0$: $\mathbf{F}$ lies on the plane.
* $s < 0$: $\mathbf{F}$ is behind the plane.

Scaling the unit normal $\mathbf{N}$ by $s$ gives the perpendicular offset vector $\mathbf{A}$, which points straight from the plane to $\mathbf{F}$:

$$\mathbf{A} = \left(\frac{\mathbf{F} \cdot \mathbf{N} + d}{\mathbf{N} \cdot \mathbf{N}}\right)\mathbf{N} = (\mathbf{F} \cdot \mathbf{N} + d)\mathbf{N}$$

To reflect $\mathbf{F}$ across the plane to its mirrored position $\mathbf{F}'$, the reflected point must appear on the **opposite side** at the **exact same perpendicular distance** from the plane:
* Subtracting $\mathbf{A}$ once ($-\mathbf{A}$) moves $\mathbf{F}$ onto the plane surface (distance $= 0$).
* Subtracting $\mathbf{A}$ a second time ($-2\mathbf{A}$) pushes it the same perpendicular distance past the plane to the other side:

$$\mathbf{F}' = \mathbf{F} - 2\mathbf{A}$$

---

## 3. Generalizing the Linear Algebra Reflection Formula
Substitute $\mathbf{A} = (\mathbf{F} \cdot \mathbf{N} + d)\mathbf{N}$ into $\mathbf{F}' = \mathbf{F} - 2\mathbf{A}$ and distribute $-2$ and $\mathbf{N}$:

$$\begin{aligned}
\mathbf{F}' &= \mathbf{F} - 2(\mathbf{F} \cdot \mathbf{N} + d)\mathbf{N} \\
&= \mathbf{F} - 2(\mathbf{F} \cdot \mathbf{N})\mathbf{N} - 2d\mathbf{N}
\end{aligned}$$

### Matrix Form
Using the dot-product identity $\mathbf{F} \cdot \mathbf{N} = \mathbf{N}^T \mathbf{F}$ and the associative property of matrix multiplication, factor $\mathbf{F}$ out to the right:

$$\begin{aligned}
\mathbf{F}' &= \mathbf{F} - 2\mathbf{N}(\mathbf{N}^T \mathbf{F}) - 2d\mathbf{N} \\
&= \mathbf{F} - 2(\mathbf{N}\mathbf{N}^T)\mathbf{F} - 2d\mathbf{N} \\
&= (\mathbf{I} - 2\mathbf{N}\mathbf{N}^T)\mathbf{F} - 2d\mathbf{N}
\end{aligned}$$

This splits the transformation into two components:
* **$3 \times 3$ Householder reflection matrix:** $\mathbf{M} = \mathbf{I} - 2\mathbf{N}\mathbf{N}^T$
* **$3 \times 1$ translation vector:** $\mathbf{T} = -2d\mathbf{N}$

### $4 \times 4$ Homogeneous Transformation Matrix
Combine $\mathbf{M}$ and $\mathbf{T}$ into a single $4 \times 4$ matrix $\mathbf{R}$:

$$\mathbf{R} = \begin{bmatrix} \mathbf{I} - 2\mathbf{N}\mathbf{N}^T & -2d\mathbf{N} \\ \mathbf{0}^T & 1 \end{bmatrix} = \begin{bmatrix} 1 - 2N_x^2 & -2N_x N_y & -2N_x N_z & -2d N_x \\ -2N_y N_x & 1 - 2N_y^2 & -2N_y N_z & -2d N_y \\ -2N_z N_x & -2N_z N_y & 1 - 2N_z^2 & -2d N_z \\ 0 & 0 & 0 & 1 \end{bmatrix}$$

Multiplying $\mathbf{R}$ by a homogeneous point $\begin{bmatrix} \mathbf{F} \\ 1 \end{bmatrix}$ produces the reflected point $\mathbf{F}'$:

$$\mathbf{R} \begin{bmatrix} \mathbf{F} \\ 1 \end{bmatrix} = \begin{bmatrix} (\mathbf{I} - 2\mathbf{N}\mathbf{N}^T)\mathbf{F} - 2d\mathbf{N} \\ 1 \end{bmatrix} = \begin{bmatrix} \mathbf{F}' \\ 1 \end{bmatrix}$$

---

## 4. C++ / GLM Implementation
> **Note:** In GLM, the outer product $\mathbf{N}\mathbf{N}^T$ maps directly to `glm::outerProduct(normal, normal)`.
>
> **Interactive Example:** A `.ggb` file with the same name as this document is also included in this directory to run in **GeoGebra 3D**, demonstrating a simple planar mirror reflecting a vector.

```cpp
glm::mat4 MirrorPass::reflectionMatrix(const glm::vec3& planePoint, const glm::vec3& planeNormal) const
{
    glm::vec3 normal = glm::normalize(planeNormal);
    float planeOffset = -glm::dot(normal, planePoint);

    glm::mat3 reflectionBasis = glm::mat3(1.0f) - 2.0f * glm::outerProduct(normal, normal);
    glm::vec3 reflectionTranslation = -2.0f * planeOffset * normal;

    glm::mat4 reflectionMatrix(reflectionBasis);
    reflectionMatrix = glm::vec4(reflectionTranslation, 1.0f);

    return reflectionMatrix;
}
