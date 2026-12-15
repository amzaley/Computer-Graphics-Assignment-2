class Plane {
    constructor(normal, point, color, shininess = 32) {
        this.normal = normal;
        this.point = point;
        this.color = color;
        this.shininess = shininess;
    }

    getUniforms() {
        return {
            normal: this.normal,
            point: this.point,
            color: this.color,
            shininess: this.shininess
        }
    }
}
