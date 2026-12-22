
import subprocess
import re
import matplotlib.pyplot as plt

#fait par ia

# Configuration
PROGRAM = "./julia"

THREADS = [2, 4, 8, 16]

METHODS = {
    0: "Itératif",
    1: "Threaded by line",
    2: "Threaded by col"
}

# Stockage des résultats
results = {
    0: [],
    1: [],
    2: []
}

def run_benchmark(method, nb_thread):
    """Exécute le programme C et récupère le temps d'exécution."""

    command = [PROGRAM, str(nb_thread), str(method), "n"]

    print(f"  Threads : {nb_thread}", end=" -> ")

    try:
        process = subprocess.run(
            command,
            capture_output=True,
            text=True,
            check=True
        )

        output = process.stdout + process.stderr

        match = re.search(
            r"Temps exécution\s*:\s*([\d.]+)s",
            output
        )

        if match:
            execution_time = float(match.group(1))
            print(f"{execution_time:.6f}s")
            return execution_time

        print("Temps non trouvé")
        return None

    except subprocess.CalledProcessError as e:
        print(f"Erreur : {e}")
        return None


# 1. Méthode itérative : une seule exécution
print("\nMéthode : Itératif")
results[0].append(run_benchmark(0, 1))


# 2. Méthodes parallèles
for method in [1, 2]:

    print(f"\nMéthode : {METHODS[method]}")

    for nb_thread in THREADS:
        results[method].append(
            run_benchmark(method, nb_thread)
        )


# 3. Génération du graphique
plt.figure(figsize=(10, 6))

# Méthode itérative : affichage d'une ligne horizontale
if results[0][0] is not None:
    plt.axhline(
        y=results[0][0],
        color="blue",
        linestyle="--",
        linewidth=2,
        label="Itératif"
    )

# Méthodes parallèles
for method in [1, 2]:

    valid_data = [
        (thread, time)
        for thread, time in zip(THREADS, results[method])
        if time is not None
    ]

    if valid_data:
        x, y = zip(*valid_data)

        plt.plot(
            x,
            y,
            marker="o",
            linewidth=2,
            label=METHODS[method]
        )


# 4. Mise en forme
plt.xlabel("Nombre de threads")
plt.ylabel("Temps d'exécution (secondes)")
plt.title("Comparaison des performances du programme Julia")

plt.xticks(THREADS)
plt.grid(True, linestyle="--", alpha=0.6)
plt.legend()

plt.tight_layout()

# 5. Sauvegarde
plt.savefig("benchmark.png", dpi=300)

print("\nGraphique sauvegardé dans benchmark.png")

plt.show()
