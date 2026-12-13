# Sistema de materiais

O material define como uma superfície responde à luz. A textura fornece
valores que podem variar sobre essa superfície. Cada objeto pode escolher
um material e, opcionalmente, uma textura.

## Fluxo geral

1. `SceneConfig::loadConfig()` lê os objetos da cena e chama
   `ObjectConfig::loadConfig()` para cada entrada.
2. `ObjectConfig` seleciona o material a partir de `material.type`. Os
   materiais predefinidos são construídos por funções C++. Os coeficientes
   informados no JSON substituem os respectivos valores da definição.
3. O mesmo carregador lê a textura opcional em `texture` e a associa ao
   material. `SceneComposer::compose()` transfere o material para a primitiva.
4. Em cada interseção, `PhongIntegrator::li()` usa a cor, a normal e a
   rugosidade amostradas no ponto atingido e aplica a resposta do material
   à luz.

## Arquivos e funções principais

| Arquivo | Responsabilidade |
| --- | --- |
| [`Color.hpp`](../../include/temprenderer/core/math/Color.hpp) | Define os tipos de cor compartilhados. |
| [`Materials.hpp`](../../include/temprenderer/core/math/Materials.hpp) e [`Materials.cpp`](../../src/temprenderer/core/math/Materials.cpp) | Definem a resposta do material, os quatro materiais predefinidos e a consulta à textura opcional. |
| [`Textures.hpp`](../../include/temprenderer/core/math/Textures.hpp) e [`Textures.cpp`](../../src/temprenderer/core/math/Textures.cpp) | Definem o contexto de amostragem e implementam as texturas sólida, de madeira e de metal. |
| [`ObjectConfig.cpp`](../../src/temprenderer/core/config/ObjectConfig.cpp) | Lê o material e a textura do JSON e mantém a compatibilidade com a configuração anterior. |
| [`PhongIntegrator.cpp`](../../src/temprenderer/renderer/PhongIntegrator.cpp) | Combina a resposta do material com as contribuições das fontes de luz. |

## Materiais disponíveis

| `material.type` | Aparência na cena padrão |
| --- | --- |
| `ceramic` | Cerâmica azul esmaltada no cone, com brilho especular claro e concentrado. |
| `rubber` | Borracha vermelha fosca no cilindro, com brilho especular fraco. |
| `galvanized_steel` | Aço no modelo especular metálico. A textura opcional `metal` adiciona manchas e riscos à esfera. |
| `wood` | Madeira marrom de brilho discreto. A textura opcional `wood` adiciona tábuas e veios ao piso. |
| `custom` | Material configurado diretamente por `ka`, `kd`, `ks`, `alpha`, `metallic` e `roughness`. |

### Exemplo de configuração

Campos de um objeto que usa o material de aço com uma textura procedural.

```json
{
  "material": { "type": "galvanized_steel" },
  "texture": { "type": "metal", "scale": 0.8 }
}
```

Sem textura, a superfície usa a cor difusa `kd`, a rugosidade do material
e a normal geométrica. Com textura, a amostra fornece a cor-base e pode
variar a rugosidade ou a normal. O coeficiente `metallic` continua sendo
uma propriedade do material.

## Esmalte da cerâmica

O material `ceramic` combina uma base pigmentada com uma camada
dielétrica transparente. Na iluminação direta, o integrador calcula o
reflexo especular do esmalte com microfacetas GGX e Fresnel de Schlick.
A refletância do esmalte é de 4% em incidência normal e aumenta em ângulos
rasantes. O integrador também reduz a contribuição direta da base conforme
a quantidade de luz refletida na entrada e na saída da camada.

A camada usa a normal da superfície e funciona com a textura ausente.
`kd` e `ka` continuam controlando a cor da base. O parâmetro opcional
`glaze_roughness` controla a largura do reflexo. O padrão é `0.24`, com
valores permitidos entre `0.04` e `1.0`. Valores menores concentram o brilho.
Valores maiores espalham o brilho por uma região mais ampla.

```json
{
  "material": { "type": "ceramic", "glaze_roughness": 0.35 }
}
```

## Compatibilidade com cenas existentes

Uma configuração `material` sem `type` continua aceitando os coeficientes
diretamente. O formato anterior `material.texture` ainda é lido. Se também
houver `texture` no objeto, o campo do objeto tem prioridade. No formato
legado, uma textura `metal` em um material sem `type` e sem `metallic`
explícito conserva o valor metálico padrão de `1.0`. No formato novo,
escolha o material `galvanized_steel` ou defina `metallic` explicitamente.

## Exemplo no projeto

Execute `make run` na raiz e clique em **Render** para ver os quatro
materiais em [`tarefa03.json`](../../tarefa03.json). Para isolar o efeito
da textura, remova o campo `texture` da esfera em uma cópia da cena e
renderize novamente. A resposta metálica continua presente e as variações
procedurais da superfície desaparecem.

Execute `make test` para verificar os materiais predefinidos, a associação
independente de textura e a leitura do formato legado. Consulte também o
[sistema de texturas](TextureSystem.md).
